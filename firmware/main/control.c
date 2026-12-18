#include "control.h"

#include <math.h>
#include "battery.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "motor.h"
#include "sdkconfig.h"
#include "servo.h"
#include "web.h"

static const char *TAG = "ctrl";

#define LOOP_MS 10
#define DT (LOOP_MS / 1000.0f)
#define NEUTRAL_BAND 0.05f
#define DEG2RAD 0.01745329252f

/* Latest command from the driver, written by the web server task */
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static struct {
    float throttle, steer;
    int gear;
    bool estop;
    uint32_t seq;
    int64_t last_rx_us;
    int driver_fd;
} s_cmd = {.gear = 100, .driver_fd = -1};

static ctrl_status_t s_status = {.state = CTRL_NO_LINK, .driver_fd = -1, .batt_mv = -1};

const char *control_state_str(ctrl_state_t s)
{
    switch (s) {
    case CTRL_ESTOP: return "estop";
    case CTRL_WAIT_NEUTRAL: return "neutral";
    case CTRL_DRIVING: return "drive";
    case CTRL_BATT_LOW: return "lowbatt";
    case CTRL_BATT_CRITICAL: return "crit";
    default: return "nolink";
    }
}

static float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

bool control_on_command(int fd, float throttle, float steer, int gear_pct, bool estop, uint32_t seq)
{
    int64_t now = esp_timer_get_time();
    bool ok;
    portENTER_CRITICAL(&s_lock);
    bool driver_alive = s_cmd.driver_fd >= 0 &&
                        (now - s_cmd.last_rx_us) < CONFIG_RC_FAILSAFE_TIMEOUT_MS * 1000LL;
    ok = !driver_alive || s_cmd.driver_fd == fd;
    if (ok) {
        s_cmd.driver_fd = fd;
        s_cmd.throttle = clampf(throttle, -1, 1);
        s_cmd.steer = clampf(steer, -1, 1);
        s_cmd.gear = gear_pct < 10 ? 10 : (gear_pct > 100 ? 100 : gear_pct);
        s_cmd.estop = estop;
        s_cmd.seq = seq;
        s_cmd.last_rx_us = now;
    }
    portEXIT_CRITICAL(&s_lock);
    return ok;
}

void control_on_client_closed(int fd)
{
    portENTER_CRITICAL(&s_lock);
    if (s_cmd.driver_fd == fd) {
        s_cmd.driver_fd = -1;
        s_cmd.last_rx_us = 0; /* failsafe on the next tick */
    }
    portEXIT_CRITICAL(&s_lock);
}

void control_get_status(ctrl_status_t *out)
{
    portENTER_CRITICAL(&s_lock);
    *out = s_status;
    portEXIT_CRITICAL(&s_lock);
}

static int signf_(float v)
{
    return (v > 0) - (v < 0);
}

/* Soft throttle ramp. Never reverses directly: slows to 0, waits, then reverses. */
static float ramp(float cur, float target)
{
    static int prev_sign = 0;   /* direction of the last movement */
    static int zero_ms = 10000; /* time spent stopped */

    int ts = signf_(target), cs = signf_(cur);
    if (cs != 0 && ts != 0 && ts != cs) {
        target = 0;
    } else if (cs == 0 && ts != 0 && prev_sign != 0 && ts != prev_sign &&
               zero_ms < CONFIG_RC_REVERSE_DWELL_MS) {
        target = 0;
    }

    bool away_from_zero = fabsf(target) > fabsf(cur);
    float step = (away_from_zero ? CONFIG_RC_ACCEL_PCT_PER_S : CONFIG_RC_DECEL_PCT_PER_S) / 100.0f * DT;
    if (target > cur) {
        cur = fminf(cur + step, target);
    } else {
        cur = fmaxf(cur - step, target);
    }

    if (cur == 0) {
        if (zero_ms < 10000) {
            zero_ms += LOOP_MS;
        }
    } else {
        zero_ms = 0;
        prev_sign = signf_(cur);
    }
    return cur;
}

/* Electronic differential: slow the inner rear wheel by the turn-radius ratio. */
static void differential(float thr, float steer, float *left, float *right)
{
    *left = *right = thr;
#ifdef CONFIG_RC_DIFF_ENABLE
    float a = fabsf(steer) * (CONFIG_RC_DIFF_FULL_LOCK_X10 / 10.0f) * DEG2RAD;
    if (a < 0.01f) {
        return;
    }
    float r = CONFIG_RC_WHEELBASE_MM / tanf(a);          /* radius at rear axle center */
    float half = CONFIG_RC_REAR_TRACK_MM / 2.0f;
    float ratio = clampf((r - half) / (r + half), 0, 1); /* inner / outer */
    if (steer > 0) {
        *right *= ratio; /* turning right: right wheel is inside */
    } else {
        *left *= ratio;
    }
#endif
}

static void control_task(void *arg)
{
    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));

    float thr = 0;
    bool armed = false;
    bool crit_handled = false;
    TickType_t last = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(LOOP_MS));
        esp_task_wdt_reset();

        int64_t now = esp_timer_get_time();
        portENTER_CRITICAL(&s_lock);
        float cmd_t = s_cmd.throttle, cmd_s = s_cmd.steer;
        int gear = s_cmd.gear, fd = s_cmd.driver_fd;
        bool estop = s_cmd.estop;
        uint32_t seq = s_cmd.seq;
        bool link = fd >= 0 && (now - s_cmd.last_rx_us) < CONFIG_RC_FAILSAFE_TIMEOUT_MS * 1000LL;
        portEXIT_CRITICAL(&s_lock);

        batt_state_t batt = battery_state();
        ctrl_state_t st;

        if (batt == BATT_CRITICAL) {
            st = CTRL_BATT_CRITICAL;
            thr = 0;
            armed = false;
            motor_stop();
            if (!crit_handled) {
                crit_handled = true;
                servo_off();
                web_wifi_off();
            }
        } else if (!link || estop || batt == BATT_LOW) {
            /* Failsafe: stop at once (coast) and center the steering. */
            st = !link ? CTRL_NO_LINK : (estop ? CTRL_ESTOP : CTRL_BATT_LOW);
            if (st == CTRL_NO_LINK && armed) {
                ESP_LOGW(TAG, "failsafe: no command for %d ms", CONFIG_RC_FAILSAFE_TIMEOUT_MS);
            }
            thr = 0;
            armed = false;
            motor_stop();
            servo_set(link ? cmd_s : 0);
        } else {
            if (!armed && fabsf(cmd_t) < NEUTRAL_BAND) {
                armed = true;
            }
            st = armed ? CTRL_DRIVING : CTRL_WAIT_NEUTRAL;
            float target = armed ? cmd_t * gear / 100.0f : 0;
            thr = ramp(thr, target);

            float l, r;
            differential(thr, cmd_s, &l, &r);
            servo_set(cmd_s);
            motor_set(l, r);
        }

        int dl, dr;
        motor_get_duty_pct(&dl, &dr);
        portENTER_CRITICAL(&s_lock);
        s_status.state = st;
        s_status.driver_fd = link ? fd : -1;
        s_status.last_seq = seq;
        s_status.duty_left = dl;
        s_status.duty_right = dr;
        s_status.batt_mv = battery_mv();
        s_status.batt_state = batt;
        portEXIT_CRITICAL(&s_lock);
    }
}

void control_start(void)
{
    /* Core 1, high priority: WiFi runs on core 0 */
    xTaskCreatePinnedToCore(control_task, "control", 4096, NULL, configMAX_PRIORITIES - 3, NULL, 1);
}

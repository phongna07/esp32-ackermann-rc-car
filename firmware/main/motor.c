#include "motor.h"

#include <math.h>
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_check.h"
#include "sdkconfig.h"

#define MOTOR_MODE   LEDC_LOW_SPEED_MODE
#define MOTOR_TIMER  LEDC_TIMER_0
#define MOTOR_RES    LEDC_TIMER_10_BIT
#define MOTOR_MAXD   ((1 << 10) - 1)

typedef struct {
    int en, in_a, in_b;
    ledc_channel_t ch;
    bool reverse;
    int scale_pct;
    int duty_pct; /* signed, for status */
} motor_t;

static motor_t s_right = {
    .en = CONFIG_RC_PIN_ENA, .in_a = CONFIG_RC_PIN_IN1, .in_b = CONFIG_RC_PIN_IN2,
    .ch = LEDC_CHANNEL_0,
#ifdef CONFIG_RC_MOTOR_RIGHT_REVERSE
    .reverse = true,
#endif
    .scale_pct = CONFIG_RC_MOTOR_RIGHT_SCALE_PCT,
};

static motor_t s_left = {
    .en = CONFIG_RC_PIN_ENB, .in_a = CONFIG_RC_PIN_IN3, .in_b = CONFIG_RC_PIN_IN4,
    .ch = LEDC_CHANNEL_1,
#ifdef CONFIG_RC_MOTOR_LEFT_REVERSE
    .reverse = true,
#endif
    .scale_pct = CONFIG_RC_MOTOR_LEFT_SCALE_PCT,
};

static void set_duty(motor_t *m, uint32_t duty)
{
    ledc_set_duty(MOTOR_MODE, m->ch, duty);
    ledc_update_duty(MOTOR_MODE, m->ch);
}

static void apply(motor_t *m, float speed)
{
    float mag = fabsf(speed);
    if (mag < 0.01f) {
        set_duty(m, 0);
        gpio_set_level(m->in_a, 0);
        gpio_set_level(m->in_b, 0);
        m->duty_pct = 0;
        return;
    }
    if (mag > 1.0f) {
        mag = 1.0f;
    }

    /* Dead-band compensation: map (0, 1] to [min, max] duty */
    const float lo = CONFIG_RC_MOTOR_MIN_DUTY_PCT;
    const float hi = CONFIG_RC_MOTOR_MAX_DUTY_PCT;
    float pct = lo + (hi - lo) * mag * (m->scale_pct / 100.0f);
    if (pct > hi) {
        pct = hi;
    }

    bool fwd = (speed > 0) != m->reverse;
    gpio_set_level(m->in_a, fwd ? 1 : 0);
    gpio_set_level(m->in_b, fwd ? 0 : 1);
    set_duty(m, (uint32_t)(pct / 100.0f * MOTOR_MAXD + 0.5f));
    m->duty_pct = (int)(speed > 0 ? pct + 0.5f : -(pct + 0.5f));
}

void motor_init(void)
{
    /* Drive every L298N input LOW before anything else (see docs/design.md, "Firmware").
     * IN1-IN4 are plain GPIO outputs; ENA/ENB are handed straight to LEDC with duty 0
     * (configuring them as GPIO first makes LEDC report a pin conflict). */
    const int pins[] = {s_right.in_a, s_right.in_b, s_left.in_a, s_left.in_b};
    uint64_t mask = 0;
    for (int i = 0; i < 4; i++) {
        mask |= 1ULL << pins[i];
        gpio_set_level(pins[i], 0);
    }
    gpio_config_t io = {
        .pin_bit_mask = mask,
        .mode = GPIO_MODE_OUTPUT,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io));
    for (int i = 0; i < 4; i++) {
        gpio_set_level(pins[i], 0);
    }

    ledc_timer_config_t t = {
        .speed_mode = MOTOR_MODE,
        .duty_resolution = MOTOR_RES,
        .timer_num = MOTOR_TIMER,
        .freq_hz = CONFIG_RC_MOTOR_PWM_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&t));

    motor_t *ms[] = {&s_right, &s_left};
    for (int i = 0; i < 2; i++) {
        ledc_channel_config_t c = {
            .gpio_num = ms[i]->en,
            .speed_mode = MOTOR_MODE,
            .channel = ms[i]->ch,
            .timer_sel = MOTOR_TIMER,
            .duty = 0,
            .hpoint = 0,
        };
        ESP_ERROR_CHECK(ledc_channel_config(&c));
    }
}

void motor_set(float left, float right)
{
    apply(&s_left, left);
    apply(&s_right, right);
}

void motor_stop(void)
{
    apply(&s_left, 0);
    apply(&s_right, 0);
}

void motor_get_duty_pct(int *left, int *right)
{
    *left = s_left.duty_pct;
    *right = s_right.duty_pct;
}

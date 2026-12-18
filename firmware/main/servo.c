#include "servo.h"

#include "driver/ledc.h"
#include "esp_check.h"
#include "sdkconfig.h"

#define SERVO_MODE   LEDC_LOW_SPEED_MODE
#define SERVO_TIMER  LEDC_TIMER_1
#define SERVO_CH     LEDC_CHANNEL_2
#define SERVO_RES    LEDC_TIMER_14_BIT
#define SERVO_HZ     50
#define PERIOD_US    (1000000 / SERVO_HZ)

static void write_us(int us)
{
    if (us < 500) {
        us = 500;
    } else if (us > 2500) {
        us = 2500;
    }
    uint32_t duty = (uint32_t)((int64_t)us * (1 << 14) / PERIOD_US);
    ledc_set_duty(SERVO_MODE, SERVO_CH, duty);
    ledc_update_duty(SERVO_MODE, SERVO_CH);
}

void servo_init(void)
{
    ledc_timer_config_t t = {
        .speed_mode = SERVO_MODE,
        .duty_resolution = SERVO_RES,
        .timer_num = SERVO_TIMER,
        .freq_hz = SERVO_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&t));

    ledc_channel_config_t c = {
        .gpio_num = CONFIG_RC_PIN_SERVO,
        .speed_mode = SERVO_MODE,
        .channel = SERVO_CH,
        .timer_sel = SERVO_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&c));
    servo_set(0);
}

void servo_set(float steer)
{
    if (steer > 1.0f) {
        steer = 1.0f;
    } else if (steer < -1.0f) {
        steer = -1.0f;
    }
#ifdef CONFIG_RC_SERVO_REVERSE
    steer = -steer;
#endif
    const float max_deg = CONFIG_RC_SERVO_MAX_ANGLE_X10 / 10.0f;
    const float us_per_deg = CONFIG_RC_SERVO_US_PER_10DEG / 10.0f;
    float us = CONFIG_RC_SERVO_CENTER_US + steer * max_deg * us_per_deg;
    write_us((int)(us + (us >= 0 ? 0.5f : -0.5f)));
}

void servo_off(void)
{
    ledc_set_duty(SERVO_MODE, SERVO_CH, 0);
    ledc_update_duty(SERVO_MODE, SERVO_CH);
}

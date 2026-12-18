#include "status_led.h"

#include "control.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#if CONFIG_RC_PIN_STATUS_LED >= 0

static void led_task(void *arg)
{
    const int pin = CONFIG_RC_PIN_STATUS_LED;
    gpio_reset_pin(pin);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    uint32_t tick = 0; /* 50 ms steps */

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(50));
        tick++;
        ctrl_status_t st;
        control_get_status(&st);
        int on;
        switch (st.state) {
        case CTRL_DRIVING: on = 1; break;
        case CTRL_NO_LINK: on = (tick / 10) % 2; break;      /* 1 Hz */
        case CTRL_BATT_CRITICAL: on = (tick % 40) == 0; break; /* 50 ms every 2 s */
        default: on = (tick / 2) % 2; break;                  /* 5 Hz */
        }
        gpio_set_level(pin, on);
    }
}

void status_led_start(void)
{
    xTaskCreatePinnedToCore(led_task, "led", 2048, NULL, 2, NULL, 1);
}

#else

void status_led_start(void) {}

#endif

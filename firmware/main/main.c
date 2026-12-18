/*
 * RC car firmware (ESP32 NodeMCU-32S, ESP-IDF 6.1)
 * See ../README.md and ../../proposal.md.
 */
#include "battery.h"
#include "control.h"
#include "esp_log.h"
#include "motor.h"
#include "nvs_flash.h"
#include "servo.h"
#include "status_led.h"
#include "web.h"

static const char *TAG = "main";

void app_main(void)
{
    /* 1. Motors off before anything else, especially before WiFi. */
    motor_init();
    /* 2. Steering to center. */
    servo_init();

    esp_err_t err = nvs_flash_init(); /* needed by the WiFi driver */
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    battery_start();
    control_start();
    status_led_start();
    web_start();

    ESP_LOGI(TAG, "ready");
}

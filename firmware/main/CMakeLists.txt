idf_component_register(
    SRCS "main.c" "motor.c" "servo.c" "battery.c" "control.c" "web.c" "status_led.c"
    INCLUDE_DIRS "."
    EMBED_TXTFILES "web/index.html"
    PRIV_REQUIRES esp_wifi esp_netif esp_event nvs_flash esp_http_server
                  esp_driver_ledc esp_driver_gpio esp_adc esp_timer lwip
)

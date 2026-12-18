#include "battery.h"

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

static const char *TAG = "batt";

/* GPIO34 = ADC1 channel 6. ADC1 keeps working while WiFi is on (ADC2 does not). */
#define BATT_UNIT     ADC_UNIT_1
#define BATT_CHANNEL  ADC_CHANNEL_6
#define BATT_ATTEN    ADC_ATTEN_DB_12
#define PERIOD_MS     100
#define OVERSAMPLE    16

static volatile int s_mv = -1;
static volatile batt_state_t s_state = BATT_NA;

const char *battery_state_str(batt_state_t s)
{
    switch (s) {
    case BATT_OK: return "ok";
    case BATT_LOW: return "low";
    case BATT_CRITICAL: return "crit";
    default: return "na";
    }
}

batt_state_t battery_state(void) { return s_state; }
int battery_mv(void) { return s_mv; }

#ifndef CONFIG_RC_BATT_MODE_OFF

static void battery_task(void *arg)
{
    adc_oneshot_unit_handle_t adc;
    adc_oneshot_unit_init_cfg_t ucfg = {.unit_id = BATT_UNIT};
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&ucfg, &adc));
    adc_oneshot_chan_cfg_t ccfg = {.atten = BATT_ATTEN, .bitwidth = ADC_BITWIDTH_DEFAULT};
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, BATT_CHANNEL, &ccfg));

    adc_cali_handle_t cali = NULL;
#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
    adc_cali_line_fitting_config_t lcfg = {
        .unit_id = BATT_UNIT, .atten = BATT_ATTEN, .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (adc_cali_create_scheme_line_fitting(&lcfg, &cali) != ESP_OK) {
        cali = NULL;
    }
#endif
    if (!cali) {
        ESP_LOGW(TAG, "no ADC calibration, using raw estimate");
    }

    float filt = -1;
    int below_cut_ms = 0, above_resume_ms = 0, below_crit_ms = 0;
    bool cut = false, critical = false;
    TickType_t last = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(PERIOD_MS));

        int sum = 0, n = 0;
        for (int i = 0; i < OVERSAMPLE; i++) {
            int raw;
            if (adc_oneshot_read(adc, BATT_CHANNEL, &raw) == ESP_OK) {
                sum += raw;
                n++;
            }
        }
        if (n == 0) {
            continue;
        }
        int raw = sum / n, pin_mv;
        if (!cali || adc_cali_raw_to_voltage(cali, raw, &pin_mv) != ESP_OK) {
            pin_mv = raw * 2500 / 4095;
        }
        float pack = pin_mv * (CONFIG_RC_BATT_DIVIDER_X1000 / 1000.0f);

        /* Low-pass, time constant ~0.5 s: rides out short sags when the motors start */
        filt = (filt < 0) ? pack : filt + (pack - filt) * 0.2f;

#ifdef CONFIG_RC_BATT_MODE_AUTO
        if (!critical && filt < CONFIG_RC_BATT_PRESENT_MV) {
            /* No divider on GPIO34: report N/A and never cut */
            s_mv = -1;
            s_state = BATT_NA;
            below_cut_ms = above_resume_ms = below_crit_ms = 0;
            cut = false;
            continue;
        }
#endif
        s_mv = (int)filt;

        below_cut_ms = (filt < CONFIG_RC_BATT_CUTOFF_MV) ? below_cut_ms + PERIOD_MS : 0;
        above_resume_ms = (filt > CONFIG_RC_BATT_RESUME_MV) ? above_resume_ms + PERIOD_MS : 0;
        below_crit_ms = (filt < CONFIG_RC_BATT_CRITICAL_MV) ? below_crit_ms + PERIOD_MS : 0;

        if (!cut && below_cut_ms >= CONFIG_RC_BATT_FILTER_MS) {
            cut = true;
            ESP_LOGW(TAG, "battery low (%d mV): motors cut", s_mv);
        } else if (cut && above_resume_ms >= CONFIG_RC_BATT_FILTER_MS) {
            cut = false;
            ESP_LOGI(TAG, "battery recovered (%d mV)", s_mv);
        }
        /* Motors are already off by then, so this is the resting voltage: latch it */
        if (!critical && below_crit_ms >= 2 * CONFIG_RC_BATT_FILTER_MS) {
            critical = true;
            ESP_LOGE(TAG, "battery CRITICAL (%d mV): switch the car off and charge", s_mv);
        }

        s_state = critical ? BATT_CRITICAL : (cut ? BATT_LOW : BATT_OK);
    }
}

void battery_start(void)
{
    xTaskCreatePinnedToCore(battery_task, "battery", 3072, NULL, 5, NULL, 1);
}

#else

void battery_start(void)
{
    ESP_LOGI(TAG, "battery sensing disabled in menuconfig");
}

#endif

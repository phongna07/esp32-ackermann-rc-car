#pragma once

#include <stdbool.h>

typedef enum {
    BATT_NA = 0,      /* sensing off, or divider not connected (auto mode) */
    BATT_OK,
    BATT_LOW,         /* motors cut: below cutoff for the filter time, until > resume */
    BATT_CRITICAL,    /* latched until power cycle: WiFi off, LED warns */
} batt_state_t;

void battery_start(void);
batt_state_t battery_state(void);
int battery_mv(void);              /* filtered pack voltage, -1 if not available */
const char *battery_state_str(batt_state_t s);

#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    CTRL_NO_LINK = 0,  /* no driver connected, or failsafe timeout */
    CTRL_ESTOP,        /* STOP latched on the web page */
    CTRL_WAIT_NEUTRAL, /* armed only after the throttle returns to neutral */
    CTRL_DRIVING,
    CTRL_BATT_LOW,
    CTRL_BATT_CRITICAL,
} ctrl_state_t;

typedef struct {
    ctrl_state_t state;
    int driver_fd;        /* socket of the client in control, -1 if none */
    uint32_t last_seq;    /* echoed back so the page can measure round-trip time */
    int duty_left, duty_right; /* signed % */
    int batt_mv;
    int batt_state;       /* batt_state_t */
} ctrl_status_t;

void control_start(void);

/* From the web socket. Values: throttle/steer -1..1, gear 10..100 %.
 * Returns false if another client is driving. */
bool control_on_command(int fd, float throttle, float steer, int gear_pct, bool estop, uint32_t seq);
void control_on_client_closed(int fd);

void control_get_status(ctrl_status_t *out);
const char *control_state_str(ctrl_state_t s);

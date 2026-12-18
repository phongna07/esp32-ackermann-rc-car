#pragma once

/* SG90 steering servo. steer: -1 (full left) .. +1 (full right). */

void servo_init(void);        /* starts at center */
void servo_set(float steer);  /* clamped to the configured max angle */
void servo_off(void);         /* stop pulses: servo goes limp, saves power */

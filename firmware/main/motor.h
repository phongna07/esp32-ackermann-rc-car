#pragma once

/* Two TT motors on an L298N. Speeds are -1..+1 (+ = forward). */

void motor_init(void);                    /* call first in app_main: pins low, PWM 0 */
void motor_set(float left, float right);  /* dead-band, scale and direction applied here */
void motor_stop(void);                    /* coast: EN = 0, IN = LOW */
void motor_get_duty_pct(int *left, int *right); /* signed duty actually output */

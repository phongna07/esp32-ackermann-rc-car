#pragma once

/* Blue LED on GPIO2:
 *  slow blink (1 Hz)  waiting for the phone
 *  on                 driving
 *  fast blink (5 Hz)  connected but stopped (STOP, waiting for neutral, low battery)
 *  short flash / 2 s  battery critical: switch the car off and charge */
void status_led_start(void);

#pragma once

/* WiFi access point + HTTP server (page at /, WebSocket at /ws). */
void web_start(void);
void web_wifi_off(void); /* used on critical battery to save power */

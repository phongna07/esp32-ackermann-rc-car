#include "web.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "control.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "sdkconfig.h"

static const char *TAG = "web";

extern const char index_html_start[] asm("_binary_index_html_start");
extern const char index_html_end[] asm("_binary_index_html_end");

static httpd_handle_t s_server;
static volatile bool s_wifi_on;

/* ---------- WiFi access point ---------- */

static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t *e = data;
        ESP_LOGI(TAG, "phone connected " MACSTR, MAC2STR(e->mac));
    } else if (id == WIFI_EVENT_AP_STADISCONNECTED) {
        wifi_event_ap_stadisconnected_t *e = data;
        ESP_LOGI(TAG, "phone left " MACSTR, MAC2STR(e->mac));
    }
}

static void wifi_start_ap(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event, NULL));

    wifi_config_t ap = {
        .ap = {
            .channel = CONFIG_RC_WIFI_CHANNEL,
            .max_connection = 3,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {.required = false},
        },
    };
    strlcpy((char *)ap.ap.ssid, CONFIG_RC_WIFI_SSID, sizeof(ap.ap.ssid));
    ap.ap.ssid_len = strlen((char *)ap.ap.ssid);
    strlcpy((char *)ap.ap.password, CONFIG_RC_WIFI_PASSWORD, sizeof(ap.ap.password));
    if (strlen(CONFIG_RC_WIFI_PASSWORD) < 8) {
        ESP_LOGW(TAG, "password shorter than 8 characters: AP is OPEN");
        ap.ap.authmode = WIFI_AUTH_OPEN;
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());
    esp_wifi_set_ps(WIFI_PS_NONE);
    s_wifi_on = true;
    ESP_LOGI(TAG, "WiFi \"%s\" up, open http://192.168.4.1", CONFIG_RC_WIFI_SSID);
}

void web_wifi_off(void)
{
    if (s_wifi_on) {
        s_wifi_on = false;
        esp_wifi_stop();
        ESP_LOGW(TAG, "WiFi off (critical battery)");
    }
}

/* ---------- HTTP + WebSocket ---------- */

static esp_err_t index_get(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, index_html_start, index_html_end - index_html_start - 1);
}

static esp_err_t ws_handler(httpd_req_t *req)
{
    int fd = httpd_req_to_sockfd(req);
    if (req->method == HTTP_GET) {
        int one = 1;
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
        ESP_LOGI(TAG, "websocket open fd=%d", fd);
        return ESP_OK;
    }

    httpd_ws_frame_t f = {0};
    esp_err_t r = httpd_ws_recv_frame(req, &f, 0);
    if (r != ESP_OK) {
        return r;
    }
    char buf[96];
    if (f.len >= sizeof(buf)) {
        return ESP_FAIL; /* not our protocol: drop the connection */
    }
    f.payload = (uint8_t *)buf;
    r = httpd_ws_recv_frame(req, &f, f.len);
    if (r != ESP_OK) {
        return r;
    }
    buf[f.len] = 0;

    /* "C <throttle> <steer> <gear> <estop> <seq>", throttle/steer in -1000..1000 */
    int t, s, g, e;
    unsigned seq;
    if (f.type == HTTPD_WS_TYPE_TEXT && sscanf(buf, "C %d %d %d %d %u", &t, &s, &g, &e, &seq) == 5) {
        control_on_command(fd, t / 1000.0f, s / 1000.0f, g, e != 0, seq);
    }
    return ESP_OK;
}

static void on_close(httpd_handle_t hd, int fd)
{
    control_on_client_closed(fd);
    close(fd);
}

/* ---------- Status push (5 Hz) ---------- */

typedef struct {
    int fd;
    size_t len;
    char text[];
} push_t;

static void push_work(void *arg)
{
    push_t *p = arg;
    httpd_ws_frame_t f = {
        .type = HTTPD_WS_TYPE_TEXT,
        .payload = (uint8_t *)p->text,
        .len = p->len,
    };
    httpd_ws_send_frame_async(s_server, p->fd, &f);
    free(p);
}

static void status_task(void *arg)
{
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(200));
        if (!s_server || !s_wifi_on) {
            continue;
        }
        ctrl_status_t st;
        control_get_status(&st);

        int fds[CONFIG_LWIP_MAX_SOCKETS];
        size_t n = CONFIG_LWIP_MAX_SOCKETS;
        if (httpd_get_client_list(s_server, &n, fds) != ESP_OK) {
            continue;
        }
        for (size_t i = 0; i < n; i++) {
            if (httpd_ws_get_fd_info(s_server, fds[i]) != HTTPD_WS_CLIENT_WEBSOCKET) {
                continue;
            }
            push_t *p = malloc(sizeof(push_t) + 160);
            if (!p) {
                continue;
            }
            int you = st.driver_fd == fds[i];
            int busy = st.driver_fd >= 0 && !you;
            p->fd = fds[i];
            p->len = snprintf(p->text, 160,
                              "{\"st\":\"%s\",\"you\":%d,\"busy\":%d,\"seq\":%lu,"
                              "\"l\":%d,\"r\":%d,\"mv\":%d,\"bs\":%d}",
                              control_state_str(st.state), you, busy,
                              (unsigned long)(you ? st.last_seq : 0),
                              st.duty_left, st.duty_right, st.batt_mv, st.batt_state);
            if (httpd_queue_work(s_server, push_work, p) != ESP_OK) {
                free(p);
            }
        }
    }
}

void web_start(void)
{
    wifi_start_ap();

    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.lru_purge_enable = true;
    cfg.close_fn = on_close;
    cfg.max_open_sockets = 5;
    ESP_ERROR_CHECK(httpd_start(&s_server, &cfg));

    static const httpd_uri_t index_uri = {.uri = "/", .method = HTTP_GET, .handler = index_get};
    static const httpd_uri_t ws_uri = {
        .uri = "/ws", .method = HTTP_GET, .handler = ws_handler, .is_websocket = true,
    };
    httpd_register_uri_handler(s_server, &index_uri);
    httpd_register_uri_handler(s_server, &ws_uri);

    xTaskCreatePinnedToCore(status_task, "status", 3072, NULL, 4, NULL, 0);
}

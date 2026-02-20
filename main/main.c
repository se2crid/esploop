#include <stdbool.h>
#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_mac.h"
#include "ip4_loopback_hook.h"
#include "lwip/inet.h"
#include "lwip/ip4_addr.h"
#include "nvs_flash.h"

static const char *TAG = "esploop";

#define AP_SSID "esploop"
#define AP_PASS ""
#define AP_CHANNEL 1
#define AP_MAX_CONN 4

#define AP_IP_ADDR "10.7.0.1"
#define AP_NETMASK "255.255.255.0"

volatile bool g_loopback_enabled = false;
ip4_addr_t g_fake_ip;

__attribute__((used)) static int (*const g_hook_link_ref)(
    struct pbuf *,
    struct netif *
) = sidestore_ip4_loopback_hook;

static void wifi_event_handler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data
)
{
    (void)arg;
    (void)event_base;

    if (event_id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t *event =
            (wifi_event_ap_staconnected_t *)event_data;
        ESP_LOGI(
            TAG,
            "Client connected: " MACSTR ", aid=%d",
            MAC2STR(event->mac),
            event->aid
        );
    } else if (event_id == WIFI_EVENT_AP_STADISCONNECTED) {
        wifi_event_ap_stadisconnected_t *event =
            (wifi_event_ap_stadisconnected_t *)event_data;
        ESP_LOGI(
            TAG,
            "Client disconnected: " MACSTR ", aid=%d",
            MAC2STR(event->mac),
            event->aid
        );
    }
}

static void init_nvs(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
        return;
    }
    ESP_ERROR_CHECK(ret);
}

void app_main(void)
{
    init_nvs();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_t *ap_netif = esp_netif_create_default_wifi_ap();
    if (ap_netif == NULL) {
        ESP_LOGE(TAG, "Failed to create default AP netif");
        return;
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(
        esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL)
    );

    ESP_ERROR_CHECK(esp_netif_dhcps_stop(ap_netif));
    esp_netif_ip_info_t ip_info = {0};
    ip_info.ip.addr = ipaddr_addr(AP_IP_ADDR);
    ip_info.gw.addr = ipaddr_addr(AP_IP_ADDR);
    ip_info.netmask.addr = ipaddr_addr(AP_NETMASK);
    ESP_ERROR_CHECK(esp_netif_set_ip_info(ap_netif, &ip_info));
    ESP_ERROR_CHECK(esp_netif_dhcps_start(ap_netif));

    wifi_config_t wifi_config = {0};
    strlcpy((char *)wifi_config.ap.ssid, AP_SSID, sizeof(wifi_config.ap.ssid));
    strlcpy((char *)wifi_config.ap.password, AP_PASS, sizeof(wifi_config.ap.password));
    wifi_config.ap.ssid_len = strlen(AP_SSID);
    wifi_config.ap.channel = AP_CHANNEL;
    wifi_config.ap.max_connection = AP_MAX_CONN;
    wifi_config.ap.authmode = strlen(AP_PASS) ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    wifi_config.ap.pmf_cfg.required = false;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    IP4_ADDR(&g_fake_ip, 10, 7, 0, 1);
    g_loopback_enabled = true;

    ESP_LOGI(TAG, "AP up: SSID=%s password=%s", AP_SSID, AP_PASS);
    ESP_LOGI(TAG, "AP IP=%s netmask=%s", AP_IP_ADDR, AP_NETMASK);
    ESP_LOGI(TAG, "Loopback enabled for destination 10.7.0.1");
}

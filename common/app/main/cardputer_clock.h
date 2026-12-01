// SPDX-License-Identifier: MIT
#pragma once

#include <stddef.h>
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"

/* SDK v9 starts SNTP only in Launcher mode. Native apps need their own Unix
 * clock for certificate date validation, without taking ownership of Wi-Fi. */
static inline void cardputer_clock_got_ip(void *arg, esp_event_base_t base,
                                         int32_t event_id, void *data)
{
    (void)arg;
    (void)base;
    (void)event_id;
    (void)data;
    esp_err_t rc = esp_netif_sntp_start();
    if (rc != ESP_OK) ESP_LOGW("app_clock", "SNTP start: 0x%x", (unsigned)rc);
}

static inline esp_err_t cardputer_start_clock(void)
{
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    config.start = false;
    esp_err_t rc = esp_netif_sntp_init(&config);
    // Respect a clock service already owned by another native app component.
    if (rc == ESP_ERR_INVALID_STATE) return ESP_OK;
    if (rc != ESP_OK) return rc;
    rc = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                     cardputer_clock_got_ip, NULL);
    if (rc != ESP_OK) {
        esp_netif_sntp_deinit();
        return rc;
    }
    // Registration precedes this check so an IP event cannot be missed. Both
    // paths may restart SNTP; the native API serializes it on the TCP/IP task.
    esp_netif_t *sta = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    esp_netif_ip_info_t ip = {};
    if (sta && esp_netif_get_ip_info(sta, &ip) == ESP_OK && ip.ip.addr != 0) {
        return esp_netif_sntp_start();
    }
    return ESP_OK;
}

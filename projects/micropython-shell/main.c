// SPDX-License-Identifier: MIT
#include "cardputer_bootloader.h"
#include "cardputer_clock.h"
#include "eh_agent.h"
#include "esp_log.h"

void esphub_micropython_main(void);
void app_main(void) {
    cardputer_check_bootloader_button();
    // No eh_manage_wifi: the original Python WLAN menu owns network state.
    esp_err_t err = eh_agent_start();
    if (err != ESP_OK) ESP_LOGW("shell", "Agent start: %s", esp_err_to_name(err));
    err = cardputer_start_clock();
    if (err != ESP_OK) ESP_LOGW("shell", "Clock start: %s", esp_err_to_name(err));
    esphub_micropython_main();
}

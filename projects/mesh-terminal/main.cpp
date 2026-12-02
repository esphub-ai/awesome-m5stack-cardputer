// SPDX-License-Identifier: MIT
#include "eh_agent.h"
#include "cardputer_bootloader.h"
#include "cardputer_clock.h"

extern "C" void mesh_terminal_main(void);

extern "C" void app_main(void)
{
    cardputer_check_bootloader_button();
    ESP_ERROR_CHECK(eh_agent_start());
    // Upstream is an off-grid LoRa terminal with no Wi-Fi code; EspHub owns Wi-Fi.
    ESP_ERROR_CHECK(eh_manage_wifi());
    ESP_ERROR_CHECK(cardputer_start_clock());
    mesh_terminal_main();
}

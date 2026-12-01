// SPDX-License-Identifier: GPL-3.0-or-later
#include "eh_agent.h"
#include "cardputer_bootloader.h"
#include "cardputer_clock.h"
extern "C" void plai_main();
extern "C" void app_main()
{
    cardputer_check_bootloader_button();
    ESP_ERROR_CHECK(eh_agent_start());
    // This pinned Plai revision has no enabled WiFi HAL; EspHub owns WiFi.
    ESP_ERROR_CHECK(eh_manage_wifi());
    ESP_ERROR_CHECK(cardputer_start_clock());
    plai_main();
}

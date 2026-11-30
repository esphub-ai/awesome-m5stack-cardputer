// SPDX-License-Identifier: MIT
#include "eh_agent.h"
#include "cardputer_bootloader.h"

extern "C" void xiaozhi_cardputer_main();

extern "C" void app_main()
{
    cardputer_check_bootloader_button();
    ESP_ERROR_CHECK(eh_agent_start());
    xiaozhi_cardputer_main();
}

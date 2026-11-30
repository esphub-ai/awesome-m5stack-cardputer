// SPDX-License-Identifier: MIT
#include "eh_agent.h"
#include "cardputer_bootloader.h"

extern "C" void factory_demo_main();

extern "C" void app_main()
{
    cardputer_check_bootloader_button();
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    factory_demo_main();
}

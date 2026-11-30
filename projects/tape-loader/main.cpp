// SPDX-License-Identifier: Apache-2.0
#include "eh_agent.h"
#include "cardputer_bootloader.h"

extern "C" void tape_loader_main();

extern "C" void app_main()
{
    cardputer_check_bootloader_button();
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    tape_loader_main();
}

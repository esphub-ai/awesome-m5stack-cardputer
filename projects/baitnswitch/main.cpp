// SPDX-License-Identifier: MIT
#include "eh_agent.h"
#include "cardputer_bootloader.h"
#include "cardputer_clock.h"

extern "C" void bs_app_main(void);

extern "C" void app_main(void)
{
    cardputer_check_bootloader_button();
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    ESP_ERROR_CHECK(cardputer_start_clock());
    bs_app_main();
}

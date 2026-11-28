// SPDX-License-Identifier: MIT
#include "eh_agent.h"

extern "C" void xiaozhi_cardputer_main();

extern "C" void app_main()
{
    ESP_ERROR_CHECK(eh_agent_start());
    xiaozhi_cardputer_main();
}

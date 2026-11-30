// SPDX-License-Identifier: MIT
#include "eh_agent.h"

extern "C" void sky_rf_deck_main();

extern "C" void app_main()
{
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    sky_rf_deck_main();
}

// SPDX-License-Identifier: MIT
#include "eh_agent.h"

extern "C" void ruview_csi_main();

extern "C" void app_main()
{
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    ruview_csi_main();
}

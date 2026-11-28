// SPDX-License-Identifier: MIT
#include "eh_agent.h"

extern "C" void userdemo_plus_main();

extern "C" void app_main()
{
    ESP_ERROR_CHECK(eh_agent_start());
    userdemo_plus_main();
}

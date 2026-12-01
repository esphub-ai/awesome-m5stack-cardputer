// SPDX-License-Identifier: GPL-3.0-or-later
#include "eh_agent.h"
#include "cardputer_bootloader.h"
#include "cardputer_clock.h"

extern "C" void cardstick_ai_native_main(void);

extern "C" void app_main(void)
{
    cardputer_check_bootloader_button();
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(cardputer_start_clock());
    // Upstream owns Wi-Fi (including station/AP settings UI and reconnect logic).
    cardstick_ai_native_main();
}

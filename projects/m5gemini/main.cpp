// SPDX-License-Identifier: MIT
#include "eh_agent.h"
#include "cardputer_bootloader.h"
#include "cardputer_clock.h"

extern "C" void m5gemini_main(void);

extern "C" void app_main(void)
{
    // Must run before upstream initializes display, keyboard, I2C, or audio.
    cardputer_check_bootloader_button();
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(cardputer_start_clock());
    // Upstream owns WiFi (including its settings UI and reconnect policy).
    // Do not call eh_manage_wifi(), which would create a second owner.
    m5gemini_main();
}

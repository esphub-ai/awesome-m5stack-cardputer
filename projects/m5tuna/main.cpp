// SPDX-License-Identifier: GPL-3.0-or-later
#include "eh_agent.h"
#include "cardputer_bootloader.h"
#include "cardputer_clock.h"

extern "C" void m5tuna_native_main(void);

extern "C" void app_main(void)
{
    cardputer_check_bootloader_button();
    ESP_ERROR_CHECK(eh_agent_start());
    // Upstream has HAVE_WIFI-guarded dead code only; its tuner owns no Wi-Fi.
    ESP_ERROR_CHECK(eh_manage_wifi());
    ESP_ERROR_CHECK(cardputer_start_clock());
    m5tuna_native_main();
}

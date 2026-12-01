// SPDX-License-Identifier: AGPL-3.0-or-later
#include "eh_agent.h"
#include "cardputer_bootloader.h"
#include "cardputer_clock.h"

extern "C" int sectrustkey_native_main(void);

extern "C" void app_main(void)
{
    cardputer_check_bootloader_button();
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(cardputer_start_clock());
    // SecTrustKey intentionally keeps Wi-Fi off by default (on-demand NTP clock sync only).
    sectrustkey_native_main();
}

// SPDX-License-Identifier: GPL-3.0-or-later
#include "eh_agent.h"
#include "cardputer_bootloader.h"
#include "cardputer_clock.h"
extern "C" void meshtastic_main();
extern "C" void app_main()
{
    cardputer_check_bootloader_button();
    // Initializes NVS without erasing it, so Arduino's initArduino() later finds
    // it ready and never reaches its erase-on-error path.
    ESP_ERROR_CHECK(eh_agent_start());
    // Meshtastic owns Wi-Fi (off by default, configured with network.wifi_*);
    // the agent reaches EspHub whenever that station link has an IP.
    ESP_ERROR_CHECK(cardputer_start_clock());
    meshtastic_main();
}

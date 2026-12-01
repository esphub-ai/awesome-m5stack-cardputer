#pragma once

#include "eh_agent.h"
#include "gemini_credentials.h"

// Called after native settings.init(), before hal.init(). These setters update
// only the native cache; its existing UI remains responsible for persistence.
template <typename Settings>
void gemini_seed_credentials(Settings& settings)
{
    if (!settings.getString("wifi", "ssid").empty()) return;
    eh_wifi_config_t networks[EH_WIFI_MAX] = {};
    const int count = eh_wifi_list(networks, EH_WIFI_MAX);
    const int selected = gemini_credentials::first_valid(networks, count, EH_WIFI_MAX);
    if (selected >= 0) {
        settings.setString("wifi", "ssid", networks[selected].ssid, false);
        settings.setString("wifi", "pass", networks[selected].password, false);
        settings.setBool("wifi", "enabled", true, false);
    }
    std::memset(networks, 0, sizeof(networks));
}

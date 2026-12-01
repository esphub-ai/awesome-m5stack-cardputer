#pragma once

#include <cstddef>
#include <cstring>

namespace gemini_credentials {
// SDK order is most-recent first. Reject empty or unterminated credentials;
// an empty password is valid (open network). No normalization or logging.
template <typename Network>
int first_valid(const Network* networks, int count, int capacity)
{
    if (!networks || count <= 0 || capacity <= 0) return -1;
    for (int i = 0; i < count && i < capacity; ++i) {
        if (networks[i].ssid[0] != '\0' &&
            std::memchr(networks[i].ssid, '\0', sizeof(networks[i].ssid)) &&
            std::memchr(networks[i].password, '\0', sizeof(networks[i].password)))
            return i;
    }
    return -1;
}
} // namespace gemini_credentials

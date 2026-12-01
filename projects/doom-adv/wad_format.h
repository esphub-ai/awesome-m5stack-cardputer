// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace doom_adv {
constexpr size_t header_size = 64;
constexpr char magic[8] = {'E', 'H', 'D', 'O', 'O', 'M', '0', '1'};

inline uint32_t read_u32(const uint8_t *p)
{
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
           (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

// The envelope identifies *converted* input, not a stock IWAD. It is not a
// sandbox for untrusted game data: the legacy engine still trusts its assets.
inline bool inspect_wad(const uint8_t *image, size_t capacity, size_t *wad_size)
{
    if (!image || capacity < header_size + 12 || !wad_size ||
        std::memcmp(image, magic, sizeof(magic)) != 0 || read_u32(image + 12) != 1) {
        return false;
    }
    const size_t size = read_u32(image + 8);
    if (size < 12 || size > capacity - header_size) {
        return false;
    }
    const auto *wad = image + header_size;
    if (std::memcmp(wad, "IWAD", 4) != 0) {
        return false;
    }
    const size_t count = read_u32(wad + 4);
    const size_t directory = read_u32(wad + 8);
    if (!count || directory < 12 || directory > size || count > (size - directory) / 16) {
        return false;
    }
    for (size_t i = 0; i < count; ++i) {
        const auto *entry = wad + directory + i * 16;
        const size_t offset = read_u32(entry);
        const size_t length = read_u32(entry + 4);
        if (offset > size || length > size - offset) {
            return false;
        }
    }
    *wad_size = size;
    return true;
}
} // namespace doom_adv

// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

// Bit-exact replacement for upstream's 65,537-entry (256 KiB) ROM table.
// Upstream indexes 0..65536 and stores round(2^32 / value), saturated at
// UINT32_MAX. A 32-bit quotient/remainder gives the same rounding without
// a large constant table or a 64-bit division in the rendering hot path.
static inline uint32_t doom_reciprocal(uint32_t value)
{
    if (value < 2) {
        return value ? UINT32_MAX : 0;
    }
    const uint32_t quotient = UINT32_MAX / value;
    const uint32_t remainder = UINT32_MAX - quotient * value;
    return quotient + (remainder + 1 >= value - value / 2);
}

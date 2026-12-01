#!/usr/bin/env python3
"""Generate original UI-only assets. No sampled audio or external artwork input.
SPDX-License-Identifier: MIT
"""
import math
from pathlib import Path
import struct
import wave

ROOT = Path(__file__).resolve().parent
RATE = 16000


def tone(name, notes):
    frames = bytearray()
    for frequency, seconds in notes:
        count = round(RATE * seconds)
        for index in range(count):
            # Raised-sine envelope eliminates sharp starts/ends; 20% amplitude.
            envelope = math.sin(math.pi * index / (count - 1)) ** 2
            value = round(6500 * envelope * math.sin(2 * math.pi * frequency * index / RATE))
            frames.extend(struct.pack('<h', value))
    path = ROOT / 'sound' / name
    path.parent.mkdir(exist_ok=True)
    with wave.open(str(path), 'wb') as output:
        output.setnchannels(1)
        output.setsampwidth(2)
        output.setframerate(RATE)
        output.writeframes(frames)


def icon():
    # Original monochrome speech frame + three rectangular equalizer bars.
    pixels = []
    for y in range(64):
        for x in range(64):
            border = (7 <= x <= 56 and (y in (9, 10, 48, 49))) or (
                9 <= y <= 49 and (x in (7, 8, 55, 56)))
            tail = (48 <= y <= 57 and (x == 19 or x == 20 or x == 19 + (57 - y)))
            bar = (18 <= x <= 23 and 25 <= y <= 36) or (
                29 <= x <= 34 and 18 <= y <= 42) or (40 <= x <= 45 and 22 <= y <= 39)
            pixels.append(0xffff if border or tail or bar else 0)
    text = '// Original geometric speech icon. SPDX-License-Identifier: MIT\n#pragma once\n#include <stdint.h>\n'
    text += 'static const uint16_t image_data_m5gemini_ui_icon[4096] = {\n'
    for start in range(0, len(pixels), 16):
        text += ','.join(f'0x{v:04x}' for v in pixels[start:start + 16]) + ',\n'
    text += '};\n'
    (ROOT / 'm5gemini_ui_icon.h').write_text(text)


if __name__ == '__main__':
    tone('error.wav', [(440, 0.07), (330, 0.09)])
    tone('snap.wav', [(880, 0.06)])
    icon()

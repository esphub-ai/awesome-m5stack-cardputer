#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Replace ALL upstream embedded art/audio. No stock pixels or samples retained.
Only dimensions and C symbol names are read from old icon files. Original
algorithmic monograms and sine-wave alerts are licensed GPL-3.0-or-later.
"""
import math
import pathlib
import re
import struct
import sys
import wave
import zlib

# Original 3x5 block alphabet, not a font extracted from any upstream asset.
FONT = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789', [
 '010101111101101','110101110101110','011100100100011','110101101101110',
 '111100110100111','111100110100100','011100101101011','101101111101101',
 '111010010010111','001001001101010','101101110101101','100100100100111',
 '101111111101101','101111111111101','010101101101010','110101110100100',
 '010101101111011','110101110101101','011100010001110','111010010010010',
 '101101101101111','101101101101010','101101111111101','101101010101101',
 '101101010010010','111001010100111','111101101101111','010110010010111',
 '110001010100111','110001010001110','101101111001001','111100110001110',
 '011100110101010','111001010010010','010101010101010','010101011001110']))

def pixels(label, w, h):
    # Border + readable two-letter monogram; differing names remain identifiable.
    out = [[0 for _ in range(w)] for _ in range(h)]
    for y in range(1, h-1):
        for x in range(1, w-1):
            if x in (1, w-2) or y in (1, h-2): out[y][x] = 0xffff
    text = label.upper()[:2]
    scale = max(1, min((w-4)//7, (h-4)//5))
    x0, y0 = (w-7*scale)//2, (h-5*scale)//2
    for i, c in enumerate(text):
        for k, bit in enumerate(FONT.get(c, FONT['X'])):
            if bit == '1':
                for sy in range(scale):
                    for sx in range(scale):
                        x, y = x0+(i*4+k%3)*scale+sx, y0+(k//3)*scale+sy
                        if 0 <= x < w and 0 <= y < h: out[y][x] = 0xffff
    return out

def chunk(kind, data):
    return struct.pack('>I', len(data))+kind+data+struct.pack('>I', zlib.crc32(kind+data)&0xffffffff)

def main(root):
    main = root/'main'
    for p in sorted((main/'apps').glob('**/assets/*.h')):
        old = p.read_text()
        arrays = re.findall(r'(?:static )?const (uint\d+_t) (image_data_\w+)\[(\d+)\]', old)
        if len(arrays) != 1 or arrays[0][0] != 'uint16_t':
            raise ValueError(f'Unaudited icon layout: {p}')
        typ, name, count = arrays[0]
        dims = re.search(r'\{\s*'+name+r',\s*(\d+),\s*(\d+)', old)
        if dims:
            w, h = map(int, dims.groups())
        else:
            # Big 56x56 icons and 12x12 glyphs omit the tImage declaration.
            w = h = math.isqrt(int(count))
        assert w*h == int(count)
        label = p.stem.replace('app_', '').replace('stat_', '')
        # Distinguish functional state symbols instead of duplicating stock art.
        labels = {'trace_ok':'OK','trace_err':'ER','trace_pending':'TX',
                  'key_pke':'PK','key_shared':'SK','key_mismatch':'KM',
                  'pos_internal':'PI','pos_external':'PE','pos_manual':'PM',
                  'chat':'CH','chat_old':'CO','sound_off':'SO','pwr':'PW','pwr1':'P1'}
        data = pixels(labels.get(p.stem, label), w, h)
        p.write_text('// SPDX-License-Identifier: GPL-3.0-or-later\n// Original procedural replacement; see replace_assets.py.\n#pragma once\n#include <stdint.h>\n'
                     +f'static const {typ} {name}[{count}] = {{\n'
                     +',\n'.join(','.join(hex(v) for v in row) for row in data)+'\n};\n')
    # Replace every WAV including currently unused USB connection sounds.
    for i, p in enumerate(sorted((main/'sound').glob('*.wav'))):
        rate, duration = 16000, 0.20
        vals = []
        for n in range(int(rate*duration)):
            t = n/rate
            freq = 330 + i*37 + (110 if t > duration/2 else 0)
            env = math.sin(math.pi*t/duration)**2
            vals.append(int(7000*env*math.sin(2*math.pi*freq*t)))
        with wave.open(str(p), 'wb') as f:
            f.setparams((1,2,rate,0,'NONE','not compressed'))
            f.writeframes(struct.pack('<'+'h'*len(vals), *vals))
    w,h = 240,135
    px = pixels('PL',w,h)
    raw = b''.join(b'\0'+b''.join(bytes((255,255,255)) if v else bytes(3) for v in row) for row in px)
    (main/'image'/'boot_logo.png').write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b''))

if __name__ == '__main__': main(pathlib.Path(sys.argv[1]))

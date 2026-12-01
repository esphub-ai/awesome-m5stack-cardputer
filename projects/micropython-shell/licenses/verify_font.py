#!/usr/bin/env python3
"""Host-side exhaustive verification; does not write outside this directory."""
from pathlib import Path
import re
import runpy

p = Path(__file__).resolve().parent
n = runpy.run_path(str(p.parent / 'modules/t5200c_8x16.py'))
assert {k for k in n if not k.startswith('__')} == {'WIDTH', 'HEIGHT', 'FIRST', 'LAST', '_FONT', 'FONT'}
assert (n['WIDTH'], n['HEIGHT'], n['FIRST'], n['LAST']) == (8, 16, 32, 127)
assert type(n['_FONT']) is bytes and type(n['FONT']) is memoryview
assert len(n['FONT']) == 1536
source = (p / 'upstream/font8x8_basic.h').read_text()
glyphs = [bytes(int(v, 16) for v in re.findall(r'0x[0-9A-Fa-f]{2}', r))
          for r in re.findall(r'\{\s*((?:0x[0-9A-Fa-f]{2}\s*,?\s*){8})\}', source)]
for c in range(32, 128):
    for y in range(16):
        b = n['FONT'][(c - 32) * 16 + y]
        for x in range(8):
            assert ((b >> (7-x)) & 1) == ((glyphs[c][y//2] >> x) & 1)
assert not any(n['FONT'][:16]) and not any(n['FONT'][-16:])
assert n['FONT'][(ord('F') - 32)*16 + 4] == 0x68
report = ('PASS: API names/constants/types, 96 glyphs, 1536 bytes; '
          'all 12288 pixels match upstream with vertical doubling and LSB-to-MSB conversion; '
          'space and DEL blank; asymmetric F orientation. '
          'Host Python verified; no device test.\n')
print(report)

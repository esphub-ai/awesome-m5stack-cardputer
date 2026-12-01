#!/usr/bin/env python3
"""Rebuild the static MicroPython font from vendored public-domain font8x8."""
from pathlib import Path
import hashlib
import re

ROOT = Path(__file__).resolve().parent
COMMIT = '8e279d2d864e79128e96188a6b9526cfa3fbfef9'
SOURCE_SHA256 = '49d8df366296b203ca3211bc0672cf2a762135bf12710735b6292756b19dffd5'
source = ROOT / 'upstream' / 'font8x8_basic.h'
raw = source.read_bytes()
assert hashlib.sha256(raw).hexdigest() == SOURCE_SHA256
text = raw.decode('utf-8')
rows = re.findall(r'\{\s*((?:0x[0-9A-Fa-f]{2}\s*,?\s*){8})\}', text)
glyphs = [bytes(int(v, 16) for v in re.findall(r'0x[0-9A-Fa-f]{2}', row)) for row in rows]
assert len(glyphs) == 128
notice = text[:text.index(' **/') + len(' **/')]
reverse = lambda b: int(format(b, '08b')[::-1], 2)
header = '''"""Public-domain font8x8 basic, vertically doubled to 8x16.
Drop-in data API for t5200c_8x16.py; not Toshiba ROM-derived.
Row-major bytes, bit 7 is the leftmost pixel. Every source row repeats twice.
U+0020..U+007F inclusive; U+007F retains upstream's blank glyph.
"""
'''
header += '# Upstream: https://github.com/dhepper/font8x8\n'
header += '# Commit: ' + COMMIT + '\n'
header += '# font8x8_basic.h SHA256: ' + SOURCE_SHA256 + '\n'
header += '# Original source notice (verbatim text, Python-comment prefixed):\n'
header += ''.join('# ' + line + '\n' for line in notice.splitlines())
header += '\nWIDTH = 8\nHEIGHT = 16\nFIRST = 0x20\nLAST = 0x7f\n_FONT = (\n'
for code in range(0x20, 0x80):
    data = bytes(v for b in glyphs[code] for v in (reverse(b), reverse(b)))
    header += "    b'" + ''.join('\\x%02x' % b for b in data) + "'  # U+%04X\n" % code
header += ')\n\nFONT = memoryview(_FONT)\n'
(ROOT.parent / 'modules/t5200c_8x16.py').write_text(header, encoding='utf-8')
print('Generated t5200c_8x16.py: 96 glyphs, 1536 bytes')

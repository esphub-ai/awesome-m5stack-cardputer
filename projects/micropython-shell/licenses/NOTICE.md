# Font source and public-domain notice

This replacement derives exclusively from dhepper/font8x8, not Toshiba ROM data.
Upstream explicitly declares this font **Public Domain** (not an inferred license).
The original notice is reproduced below without changes; the complete original
header and README are preserved in `upstream/`.

- Repository: https://github.com/dhepper/font8x8
- Pinned commit: `8e279d2d864e79128e96188a6b9526cfa3fbfef9`
- Exact source: https://github.com/dhepper/font8x8/blob/8e279d2d864e79128e96188a6b9526cfa3fbfef9/font8x8_basic.h
- Source SHA256: `49d8df366296b203ca3211bc0672cf2a762135bf12710735b6292756b19dffd5`
- Upstream README SHA256: `885cc022fa9c844695b364e77e6a18ab2be74678a181827f1ce893071205cb65`

## Original notice

```text
/**
 * 8x8 monochrome bitmap fonts for rendering
 * Author: Daniel Hepper <daniel@hepper.net>
 *
 * License: Public Domain
 *
 * Based on:
 * // Summary: font8x8.h
 * // 8x8 monochrome bitmap fonts for rendering
 * //
 * // Author:
 * //     Marcel Sondaar
 * //     International Business Machines (public domain VGA fonts)
 * //
 * // License:
 * //     Public Domain
 *
 * Fetched from: http://dimensionalrift.homelinux.net/combuster/mos3/?p=viewsource&file=/modules/gfx/font8_8.asm
 **/
```

## Transformation

Select U+0020 through U+007F (inclusive). Reverse bits in each row byte
because upstream stores the leftmost pixel in bit 0 whereas the replacement
uses bit 7. Repeat every row twice vertically; there is no horizontal scaling,
reshaping, padding change or Toshiba glyph reuse. U+007F is blank upstream,
unlike the original module's house-like glyph. This is an API-compatible font
replacement, not a pixel-identical substitute.

## Rebuild and verify

From this project directory run `python3 licenses/build_font.py` and
`PYTHONDONTWRITEBYTECODE=1 python3 licenses/verify_font.py`.
The verifier checks the original module's fixed API contract and every pixel against the public-domain source; it does not require or redistribute the original BIOS-derived module.
The replacement itself needs only built-in `memoryview`, not the build tools.

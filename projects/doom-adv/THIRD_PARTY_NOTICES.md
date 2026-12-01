# Doom ADV third-party notices

## Source and attribution

This is an integration of [zspuspoki/CardPuterAdvancedDoom](https://github.com/zspuspoki/CardPuterAdvancedDoom/tree/64ca89862472a2cdbdc5d57a8094c19ab4f2f9a5), pinned to commit `64ca89862472a2cdbdc5d57a8094c19ab4f2f9a5` with a SHA-256-verified FetchContent archive. It retains its Cardputer ADV keyboard, ES8311 audio, and display implementation.

Upstream credits include:

- doomhack's [GBADoom](https://github.com/doomhack/GBADoom), derived from PrBoom/Doom;
- id Software and the PrBoom contributors identified in the engine source headers;
- Forairaaaaa / M5Stack's hardware application code;
- portions of [Retro-Go](https://github.com/ducalex/retro-go);
- [LovyanGFX](https://github.com/lovyan03/LovyanGFX) and its included third-party font/driver notices.

## Code licensing

The upstream root MIT license does **not** relicense the entire engine. For example, `components/GBADoom/source/d_main.c` explicitly grants GNU GPL version 2 or (at your option) any later version. A copy of GPL version 2 is provided in [GPL-2.0.txt](GPL-2.0.txt). Other fetched files retain their own copyright and license notices, including those in `components/LovyanGFX/license.txt`.

Our original loader, asset preparation utility, tests and integration files marked `SPDX-License-Identifier: MIT` retain that license. The linked firmware contains GPL-covered engine code; do not label the complete application/firmware as MIT-only. Anyone redistributing the firmware must fulfill the applicable GPL corresponding-source and notice requirements, including the pinned sources, local patch, build/integration files and dependencies used for that release. A repository link alone is not a substitute for arranging compliant source delivery for a binary release.

The source archive is fetched at build time rather than copied into this repository. `doom_adv/esphub.patch` is the full local adaptation of the pinned application. The firmware build excludes `source/iwad/*.c` and `source/doom_iwad.c`.

## Game data is separate

No Doom IWAD, WAD-derived C array, soundtrack, commercial game content or data-partition image is included in this project or its CI firmware artifacts. The upstream preprocessed shareware data has a distinct rights chain that the root code license does not cover; this integration does not grant permission to redistribute it.

Supply only game data you are authorized to use, converted to the pinned engine's format. The local `prepare_wad.py` utility does not download assets, grant rights or automatically publish its output. Do not commit its input/output or upload them as public release artifacts without the necessary authorization. Freedoom has its own data license and may be an alternative, but it still requires compatible conversion, flash-budget and gameplay validation; a stock Freedoom IWAD is not a drop-in file for this port.

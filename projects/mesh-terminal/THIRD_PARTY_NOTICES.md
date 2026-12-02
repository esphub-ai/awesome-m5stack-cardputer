# Cardputer Mesh Terminal source and third-party notices

This file is not legal advice.

## Cardputer Mesh Terminal (upstream application)

Source: https://github.com/dfanx/Cardputer-Mesh-Terminal/tree/f95938be302ea8aa3c262db4f9c5a66ae20c01fe

- **No license.** At the pinned commit the repository has no LICENSE/COPYING file, its README and `THIRD_PARTY_NOTICES.md` contain no grant for the project's own code, and the reviewed upstream source files carry no copyright or SPDX license headers. Without a grant, all rights remain with the upstream author by default.
- **Integration basis.** This repository has previously excluded unlicensed repositories (see `docs/native-port-status.md`). This port was made because the repository owner was informed of the missing license and explicitly decided to proceed. That decision is the only basis recorded here: it is **not** a license from the upstream author, this project does not claim the code is open source, licensed or authorized for redistribution, and it does not apply MIT, GPL or any other license to upstream code. The upstream author was not contacted and no issue was opened.
- Upstream source is fetched at build time from the pinned archive; it is not copied into this repository. Only the minimal adaptation in `mesh_terminal_native/esphub.patch` is checked in.
- Upstream's own notice (`THIRD_PARTY_NOTICES.md`, Traditional Chinese) states that the default firmware statically links `sh123/esp32_codec2@1.0.7`, whose package declares GPL-3.0, and that anyone distributing a firmware binary must satisfy GPL-3.0's corresponding-source and license obligations. That statement is preserved below.

## Statically linked components

| Component | Version | License | Notes |
| --- | --- | --- | --- |
| [sh123/esp32_codec2_arduino](https://github.com/sh123/esp32_codec2_arduino/tree/15a27e1e7531f7f3f1c82deadbef6c4372f41d76) | 1.0.7 | Package `LICENSE`: **GPL-3.0** (`GPL-3.0.txt`, verbatim) | Codec2 by David Rowe and contributors ([drowe67/codec2](https://github.com/drowe67/codec2)); individual source files carry **LGPL-2.1** headers (`licenses/LGPL-2.1.txt`); `kiss_fft` is BSD-3-Clause, Mark Borgerding (`licenses/kiss_fft-BSD-3-Clause.txt`). Linked by default for Codec2 700C voice, as in upstream's default build. Built with `CODEC2_MODE_EN_DEFAULT=0`, `CODEC2_MODE_700C_EN=1`. |
| [espressif/arduino-esp32](https://components.espressif.com/components/espressif/arduino-esp32/versions/3.3.13) | 3.3.13 | LGPL-2.1 core (`licenses/LGPL-2.1.txt`) and per-library notices in the component | Used as an ESP-IDF component; only SPI, Wire, FS, SD, LittleFS and Preferences libraries are compiled. Its managed dependencies (e.g. `joltwallet/littlefs`) keep their own licenses. |
| [mikalhart/TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus/tree/c093432911f5e1a2f54844976d3a14ec212f2403) | 1.1.0 | LGPL-2.1-or-later (source header), Mikal Hart | `licenses/LGPL-2.1.txt` |
| [jgromes/RadioLib](https://github.com/jgromes/RadioLib/tree/034126ef3b5305394d1e4e14a5049482ec10c1c4) | 7.7.1 | MIT, Jan Gromeš | `licenses/RadioLib-MIT.txt` |
| [m5stack/M5Cardputer](https://github.com/m5stack/M5Cardputer/tree/e0232804763d3e42d7e9be90e43cf6e1c9e7565b) | 1.1.1 | MIT (SPDX headers), M5Stack | Bundled `Adafruit_TCA8418` driver: BSD, Limor Fried / Adafruit Industries (`licenses/Adafruit_TCA8418-BSD.txt`). |
| [m5stack/M5Unified](https://github.com/m5stack/M5Unified/tree/96576a14247ddc935149145aa6b51943464120f1) | 0.3.0 | MIT, M5Stack | `licenses/M5Unified-MIT.txt` |
| [m5stack/M5GFX](https://components.espressif.com/components/m5stack/m5gfx/versions/0.3.0) | 0.3.0 | MIT, M5Stack, derived from LovyanGFX | `licenses/M5GFX-MIT.txt`, `licenses/LovyanGFX.txt`. The UI uses the embedded `efontTW_12` font: /efont/ Electronic Font Open Laboratory, BSD (`licenses/efont.txt`). |
| EspHub SDK | v9.1.0 | MIT | `licenses/esphub-sdk.txt` |
| ESP-IDF | v5.5.4 | Apache-2.0 and component notices | Provided by the build environment. |

`z3t0/IRremote`, listed in upstream `lib_deps`, is not compiled or linked: no upstream source references it.

## Assets

Upstream ships no images, audio files or fonts of its own; alert tones are generated in code and the UI font comes from M5GFX. No upstream firmware binaries, screenshots or deployment bundles are copied.

## Binary distribution

A distributed `app.bin` statically links the GPL-3.0-declared Codec2 package and LGPL-2.1 components. Distributors must ship these notices and license texts and provide the complete corresponding source for the exact build: this project directory (wrapper, patch and build configuration), the pinned archives above, the repository's shared builder and bootloader-key code, EspHub SDK v9.1.0 and ESP-IDF v5.5.4 with their notices. A standalone `app.bin` is not a complete source distribution.

GPL/LGPL obligations of the linked components do not supply a license for the upstream Mesh Terminal code itself, whose status is described above. Any public distribution of this firmware depends on the repository owner's decision recorded here; this project makes no representation that it is permitted by the upstream author.

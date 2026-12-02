# Third-Party Notices — lorascout

- **Upstream project:** `meister5/lorascout` pinned at commit `66e76fb8c333baeffcfb6bfd87e2ed8339dbfd1a` (archive SHA256 `f3b2effc3e05f536aeb0ca58f7a45a189dbf8468617224c560940e25163b9871`). MIT License, Copyright (c) 2026 Eren Altuntas; see [LICENSE.txt](LICENSE.txt). Upstream's prebuilt `lorascout-app.bin` is not used or redistributed. The firmware is compiled from source.
- **Port modifications:** `lorascout_native/esphub.patch`, `lorascout_native/lorascout_entry.cpp`, `main.cpp` and the build files in this directory are EspHub integration code under the same MIT terms. These changes are made by the porter, not by upstream:
  - `setRxBufferSize()` is moved before `HardwareSerial::begin()`;
  - the PSRAM-only export index is replaced by an on-card `export.idx`;
  - GeoJSON/KML/GPX exports are streamed as `.part` files and then renamed;
  - an Arduino `loopTask` entry is added, and `initArduino()` is not called, so its conditional NVS erase cannot run.
  
  The PI4IOE5V6408 P0 antenna-switch enable is **upstream code** (`src/hal/cap.cpp`), not a port change.
- **M5Cardputer** `m5stack/M5Cardputer` 1.1.1, commit `e0232804763d3e42d7e9be90e43cf6e1c9e7565b` (archive SHA256 `6f9f80a019c9362f0f432e43e4a778786c429c1baa1d1cf6ffda468874896ef7`). MIT License, SPDX headers "2025 M5Stack Technology CO LTD". Its `src/utility/Adafruit_TCA8418/` files are by Limor Fried (Adafruit Industries) under the BSD license named in their headers. The referenced `license.txt` is not in the M5Cardputer archive; see [adafruit/Adafruit_TCA8418](https://github.com/adafruit/Adafruit_TCA8418).
- **M5Unified** `m5stack/M5Unified` commit `96576a14247ddc935149145aa6b51943464120f1`. MIT License, Copyright (c) 2021 M5Stack. This includes `PI4IOE5V6408_Class`, which upstream uses for the antenna switch.
- **M5GFX** `m5stack/m5gfx` 0.3.0 (ESP Component Registry). MIT License, Copyright (c) 2021 M5Stack. Bundled LovyanGFX and font notices are retained in the fetched component.
- **RadioLib** `jgromes/radiolib` 7.2.1 (ESP Component Registry). MIT License, Copyright (c) 2018 Jan Gromeš.
- **Arduino core for ESP32** `espressif/arduino-esp32` 3.3.13 (ESP Component Registry). **LGPL-2.1**. It is statically linked as an ESP-IDF component. The complete corresponding source is public: this directory, the pinned upstream archives and the pinned registry components rebuild an equivalent image with `scripts/build.py`. Users may therefore modify and relink the library. Only the Arduino core plus its SPI, FS, SD and Preferences libraries are compiled (`CONFIG_ARDUINO_SELECTIVE_COMPILATION`).
- **EspHub SDK** v9.1.0 (`esphub-ai/esphub-sdk`): MIT. **ESP-IDF** v5.5.4: Apache-2.0, with component licenses as shipped by Espressif.

No upstream media, map tiles or binaries are bundled.

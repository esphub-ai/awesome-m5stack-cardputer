# lorascout LoRa coverage mapper (Cardputer ADV + Cap LoRa-1262)

EspHub port of [meister5/lorascout](https://github.com/meister5/lorascout/tree/66e76fb8c333baeffcfb6bfd87e2ed8339dbfd1a), pinned at commit `66e76fb8c333baeffcfb6bfd87e2ed8339dbfd1a` (MIT License, copyright 2026 Eren Altuntas; see [LICENSE.txt](LICENSE.txt)), for `m5stack/cardputer-adv` only.

lorascout logs what the SX1262 hears at every GNSS fix while you walk: noise-floor sweeps, passively decoded packets (Meshtastic, LoRaWAN or custom presets), and beacon/rover link measurements with RSSI, SNR, distance, bearing and missed frames. Sessions are written to microSD as CSV logs plus GeoJSON, KML and GPX maps.

Preview images in `images/` are **simulated**. They are rendered on the host by upstream's unmodified `src/app/ui.cpp` and `lib/core` drawing code, using synthetic survey data: Rover, Listen, the main menu, the first-boot region picker and the session summary. They are not photos of hardware.

## Requirements

- **M5Stack Cardputer ADV** (`m5stack/cardputer-adv`). The original Cardputer has no Cap-Bus header and is not supported.
- **M5Stack Cap LoRa-1262 (U214)** with its LoRa antenna fitted: SX1262 plus ATGM336H-6N GNSS. Without the cap, upstream stops on a `NO CAP DETECTED` / `RADIO NOT FOUND` screen.
- **A GNSS fix** for positioned samples. Without one, samples are still logged but counted as "without fix", and the maps contain no points.
- **A FAT-formatted microSD card.** Without one you can still survey on screen, but nothing is recorded.
- **Frequency band: 868–923 MHz.** Firmware refuses to transmit outside this range. **You must pick your regulatory region on first boot**; there is no default. Set your antenna gain in Settings (power limits are EIRP). Only Beacon and Rover modes transmit, and the operator is responsible for every transmission (see upstream [COMPLIANCE.md](https://github.com/meister5/lorascout/blob/66e76fb8c333baeffcfb6bfd87e2ed8339dbfd1a/docs/COMPLIANCE.md)). Listen mode records other people's traffic; it stores a payload hash by default.

Keys: `;`/`.` up/down, `,`/`/` change value, `Enter` select/start/stop, `` ` `` or `del` back. Hold **Esc** (`` ` ``) while powering on to return to the EspHub Bootloader.

## Output files (microSD, unchanged from upstream)

Each session writes `/lorascout/<session-id>/` on the card: `session.json`, live `sweep.csv`/`packets.csv`/`link.csv`/`track.csv`, then `points.geojson`, `points.kml` and `track.gpx` at session close. During a session the port also keeps a temporary `export.idx`; see below. Settings stay in the upstream `lorascout` NVS namespace. The port does not mount or write the EspHub `data` (LittleFS) partition.

## EspHub integration

Upstream is a PlatformIO/Arduino (arduino-esp32 2.x) project. At the user's request it is built through ESP-IDF instead, with **arduino-esp32 3.3.x (pinned 3.3.13) as an ESP-IDF component**, like `userdemo-plus`. It builds on stock ESP-IDF v5.5.4 with EspHub SDK v9.1.0 and no PSRAM.

- `main.cpp` checks Esc for the EspHub Bootloader first, then starts `eh_agent`, then SDK-managed Wi-Fi (`eh_manage_wifi()`; upstream has no Wi-Fi code), then the app-owned SNTP clock, then `lorascout_main()`.
- `lorascout_native/lorascout_entry.cpp` replaces Arduino's autostart (`CONFIG_AUTOSTART_ARDUINO=n`). It runs upstream's unchanged `setup()`/`loop()` in a `loopTask` pinned to core 1, which keeps upstream's split: sampler on core 0, UI and microSD on core 1. `initArduino()` is not called. In this configuration it would only set the log level and call `nvs_flash_init()`, which wipes the default NVS partition on some errors. NVS is shared with EspHub and is already initialised, without erasing, by the SDK. No `nvs_flash_erase()` is added.
- `lorascout_native/CMakeLists.txt` fetches the pinned upstream archive (SHA256-checked), compiles `lib/core`, `src/app`, `src/hal` and `src/main.cpp`, and applies `esphub.patch`. It also fetches M5Cardputer 1.1.1 (the PlatformIO registry release matching upstream's `^1.0.3`) for the ADV TCA8418 keyboard reader. Dependencies are pinned M5Unified (`96576a14`), M5GFX 0.3.0, RadioLib 7.2.1 and arduino-esp32 3.3.13. Only the Arduino SPI, FS, SD and Preferences libraries are compiled.
- `post_project.cmake` compiles the registry RadioLib component in Arduino mode and adds its `src/hal/Arduino/ArduinoHal.cpp`. Upstream constructs `Module(..., SPI)` with RadioLib's Arduino HAL, as PlatformIO does. `lorascout_native` keeps upstream's `-Wall -Wextra` and does not make format warnings fatal (`uint32_t` is `long unsigned int` on Xtensa) or RadioLib header warnings (`-Woverloaded-virtual`); upstream does not build with `-Werror`.
- Install the standalone `app.bin` through normal EspHub App OTA, which uses the device's actual partition table. There is no prefix-partition migration and no new partition.

### Antenna switch (PI4IOE5V6408 P0)

The Cap LoRa-1262 routes the SX1262 to its antenna through an FM8625H switch. That switch is controlled by P0 of a PI4IOE5V6408 I²C expander at `0x43` (SDA G8, SCL G9), and P0 must be driven high. **Upstream already does this** in `src/hal/cap.cpp`: it probes the expander, sets P0 as a push-pull output (not high-impedance) and drives it high. Upstream then refuses to start a session if this fails (`ANTENNA PATH OFF`). The port keeps that code unchanged, so no port-side antenna change was needed. The expander probe also tells the -1262 apart from the older Cap LoRa868.

### Port-side changes (`lorascout_native/esphub.patch`)

These changes are made by the porter, not by upstream:

1. **GNSS UART buffer** (`src/hal/gnss.cpp`). `setRxBufferSize(2048)` now runs before `HardwareSerial::begin()`. arduino-esp32 ignores it after `begin()` (in 2.x as well as 3.x) and keeps a 256-byte buffer.
2. **Maps without PSRAM** (`src/app/app.{h,cpp}`, `src/hal/storage.{h,cpp}`). Upstream builds GeoJSON/KML/GPX from an index allocated only in PSRAM. The Cardputer ADV has none, so upstream would write CSVs and `session.json` but never the maps. The port changes two things:
   - **Index on the card.** The index is now streamed as fixed-size records to `export.idx` in the session directory. It uses no extra RAM, which is shared with EspHub's Wi-Fi/TLS, and keeps upstream's 20,000-point cap and `"truncated"` flag. The file is deleted after a successful export.
   - **Streamed exports.** At close, each document is appended to `<name>.part` in 8 KiB chunks, then renamed into place. `points.geojson` is renamed last because its presence marks a session as exported. This replaces upstream's whole-document KML/GPX strings and its `.part` chunk rewrite, which overwrote earlier chunks.

The CSV logs remain the complete record, as upstream intended.

## Verification

- Upstream host tests (`make test` at the pinned commit, g++ 13.2, C++17): 9 suites, 3,102 checks, all passed. They cover only `lib/core`, which the port does not modify.
- Firmware: built for `m5stack/cardputer-adv` with ESP-IDF v5.5.4 + EspHub SDK v9.1.0. The resulting image passes `scripts/build.py`'s image and SDK-version checks and fits the 4 MiB app slot.

**Not verified on hardware.** A successful build is not hardware acceptance. None of the following has been tested on a real Cardputer ADV + Cap LoRa-1262:

- Esc bootloader return;
- TCA8418 keyboard input;
- display;
- PI4IOE5V6408 antenna-switch control;
- SX1262 receive, transmit, sweep RSSI and CAD;
- regional power and duty-cycle limits on air;
- ATGM336H NMEA reception and fixes;
- sharing the microSD/LoRa SPI bus;
- CSV and map export contents;
- NVS settings persistence;
- battery reading;
- EspHub Wi-Fi/OTA running alongside the radio.

Upstream does not use BLE.

## License

lorascout is MIT (`LICENSE.txt`). M5Cardputer is MIT and includes BSD-licensed Adafruit TCA8418 register code. Dependency notices are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

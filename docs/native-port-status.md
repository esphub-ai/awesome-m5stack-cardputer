# Cardputer ADV native migration status

Source review and implementation date: 2026-12-01. Scope is the full 325-entry M5Burner Cardputer ADV catalog audit (244 unique GitHub repositories) for source-visible, commercially redistributable, non-Arduino, non-MicroPython native ESP-IDF applications compatible with the repository's stock ESP-IDF v5.5.4 + EspHub SDK v9.1.0 8 MiB flash environment, after Doom ADV was merged. Build verification is not hardware acceptance.

## Integrated application sources

| Project | Boards | License | Source integration | Important conditions |
|---|---|---|---|---|
| [BaitnSwitch](../projects/baitnswitch/README.md) | `cardputer-adv` | MIT | Original native Switch RCM USB-host payload injector | User-supplied payloads on microSD; USB-host OTG injection unverified on hardware |
| [BreezyBox](../projects/breezybox/README.md) | `cardputer`, `cardputer-adv` | MIT (+ CC BY-SA 4.0 `ccleste`) | Original native Unix shell & VT with vi, wget, SSH, BLE keyboard, Lua, built-in apps | Mounts EspHub LittleFS `data` partition; owns on-demand Wi-Fi via `wifi` command |
| [CARDSTICK AI](../projects/cardstick-ai/README.md) | `cardputer`, `cardputer-adv` | GPL-3.0 | Original native Gemini Live voice + keyboard text assistant (M5Gemini fork) | Own Gemini API key; original replacement UI icon & alerts; owns Wi-Fi/AP UI |
| [M5Gemini](../projects/m5gemini/README.md) | `cardputer-adv` | GPL-3.0 | Original native Gemini Live application, keyboard/audio/HAL | Own API key and supported model; original replacement alerts/art; concurrent streaming/SDK heap needs measurement |
| [M5MonsterC5 Companion](../projects/m5monsterc5/README.md) | `cardputer`, `cardputer-adv` | MIT | Original native companion UI for M5MonsterC5 ESP32-C5 add-on board (JanOS) | Requires external M5MonsterC5 hardware over Grove/UART; hardware behavior unverified |
| [M5Tuna](../projects/m5tuna/README.md) | `cardputer-adv` | GPL-3.0 | Original native tuner and real Q DSP implementation | ADV microphone/pitch accuracy and SDK coexistence need hardware validation |
| [Plai](../projects/plai/README.md) | `cardputer-adv` | GPL-3.0 | Original native Meshtastic/LoRa communicator | SX1262 LoRa CAP + microSD; replaced unverified stock media; radio region/operation unverified |
| [SecTrustKey](../projects/sectrustkey/README.md) | `cardputer-adv` | AGPL-3.0 | Original native FIDO2, OpenPGP, PIV & TOTP hardware security key | Uses EspHub `data` partition fallback when `stk_store`/`fido_store` is absent; keeps Wi-Fi off except on-demand NTP; USB HID/CCID & button confirmation unverified on hardware |
| [USB of Babel](../projects/babel-usb/README.md) | `cardputer-adv` | MIT | Original native infinite virtual MTP USB drive & interactive path lookup | USB MTP host enumeration and IMU/display behavior unverified on hardware |

All nine build as native ESP-IDF applications with stock ESP-IDF v5.5.4 and EspHub SDK v9.1.0 without PSRAM. They keep Esc bootloader recovery, actual-device-table App OTA, and shared NVS (no automatic `nvs_flash_erase()`); no prefix migration, Arduino fallback, or fake substitute application is added. Their real project IDs are registered as private integration drafts. Source pins, licenses, media provenance, and verification boundaries are in each project directory.

## Full M5Burner Cardputer ADV catalog audit (325 entries / 244 repos)

- **Already integrated prior to this batch**: `m5stack/M5Cardputer-UserDemo` (`factory-demo`, `userdemo-plus`), `78/xiaozhi-esp32` (`xiaozhi`, `xiaozhi-cardputer`, `xiaozhi-adv-car`), `slowlane112/Cardputer_8_Bit_Tape_Loader` (`tape-loader`), `zspuspoki/CardPuterAdvancedDoom` (`doom-adv`, PR #9).
- **Outside native ESP-IDF scope**: 172 Arduino / PlatformIO-Arduino repositories, 24 binary/README-only repositories, 6 Python/MicroPython-only repositories, 1 Rust repository (`TacoDelPaco/stickzero`), 3 unavailable/404 repositories.
  - Exception: Arduino / PlatformIO-Arduino sources are ported only when a user explicitly requests them, as arduino-esp32 3.x ESP-IDF components on the same stock IDF/SDK baseline. See [User-requested Arduino-as-component ports](#user-requested-arduino-as-component-ports).
- **Native ESP-IDF / hybrid repositories explicitly excluded (verified reasons)**:
  - `BeanPieChen/MicroPythonShell`: MicroPython runtime explicitly cancelled by the owner; its source integration and private EspHub draft were removed.
  - `indecenti/NucleoOs`: PolyForm Noncommercial License 1.0.0 (non-commercial restriction).
  - `jblanked/Picoware`: Cardputer port targets MicroPython (`src/MicroPython/Cardputer`), not native ESP-IDF.
  - `engneer-hamachan/area512`: FemtoRuby + MicroPython OS requiring custom `bootloader_components` and a 6 MiB factory partition.
  - `therezor/cardputer-ai`: Bundles a 5.7 MB model trained on CC BY-NC-SA 4.0 (DailyDialog) and CC BY-NC 3.0 (SciQ) datasets (non-commercial restriction noted in upstream `NOTICE.md`) and exceeds the EspHub app slot alongside A/B Launchers.
  - `therezor/pocket-notes`: Bundles a 6.18 MB TinyDecide `model.bin` (~6.4 MiB total with app), exceeding total remaining flash on 8 MiB Cardputer ADV after EspHub's 2 MiB A/B Launchers.
  - `therezor/pocket-apocalypse`: 5.8 MB Doom II mod (Scythe + Ashes 2063) with non-redistributable WAD assets; `doom-adv` already provides the clean GPL engine.
  - `facebookincubator/muse-gadget-sdk`: Strictly requires ESP-IDF v6.0.3 (`mbedtls/private/gcm.h`, `psa_crypto_driver_esp_ecdsa.h`, IDF 6.0 `ble_coex.c`), incompatible with the repository CI's fixed `espressif/idf:v5.5.4`.
  - `wisnc/crub`: Custom bootloader/launcher (`bootloader_components`) with no license.
  - `Eun0us/Shell-ESP32`: Generic UART ESP32 shell without Cardputer display/keyboard drivers and no license.
  - `0xhalloween/Flipper-Zero-ESP32-ADV` & `ElicoftZ/Flipper-Zero-meets-M5Stack-Cardputer`: Unresolved ESP32/ADV contribution permission gap (and ElicoftZ additionally patches closed-source `libnet80211.a`). Detailed below.

## User-requested Arduino-as-component ports

These Arduino / PlatformIO-Arduino applications fall outside the native-only audit scope above. They are integrated only because a user explicitly asked for them. Each one:

- builds `espressif/arduino-esp32` 3.3.x as an ESP-IDF component, following the `userdemo-plus` precedent, on stock ESP-IDF v5.5.4 + EspHub SDK v9.1.0 without PSRAM;
- keeps `CONFIG_AUTOSTART_ARDUINO=n`, so `app_main` runs Esc recovery and SDK startup first;
- never adds an NVS erase.

| Project | Boards | License | Source integration | Important conditions |
|---|---|---|---|---|
| [lorascout](../projects/lorascout/README.md) | `cardputer-adv` | MIT (+ LGPL-2.1 arduino-esp32) | `meister5/lorascout@66e76fb8` LoRa coverage mapper; upstream `setup()`/`loop()` in a core-1 loop task, `initArduino()` skipped; port patch for the GNSS UART buffer and PSRAM-free maps (on-card export index, streamed GeoJSON/KML/GPX) | Cap LoRa-1262 + GNSS fix + microSD; 868–923 MHz with mandatory region choice; upstream already drives PI4IOE5V6408 P0 for the antenna switch; radio/GNSS/SD unverified on hardware |
| [Cardputer Mesh Terminal](../projects/mesh-terminal/README.md) | `cardputer-adv` | **None: upstream has no license file or grant** (statically linked `esp32_codec2` package GPL-3.0; LGPL-2.1 arduino-esp32) | `dfanx/Cardputer-Mesh-Terminal@f95938be` off-grid LoRa group terminal; upstream `setup()`/`loop()` on a 32 KiB loop task, `initArduino()` skipped; port patch only moves history to the EspHub `data` partition and ports PBKDF2 to Mbed TLS 3 | Integrated at the repository owner's informed decision; not represented as licensed or authorized by the upstream author (not contacted); Cap LoRa-1262 + antenna, transmit off until the antenna check; fixed upstream TW plan 920.125–922.725 MHz, 14 dBm; history limited by `data` size; upstream already drives PI4IOE5V6408 P0 for the antenna switch; radio/GNSS/voice/storage unverified on hardware |
| [Meshtastic](../projects/meshtastic/README.md) | `cardputer-adv` | GPL-3.0 (+ LGPL-2.1 arduino-esp32) | Official `meshtastic/firmware@54e0d8d0` (v2.7.26) built from the pinned, SHA-256-checked source archive with its 67 PlatformIO lib_deps fetched the same way; upstream `setup()`/`loop()` run from `app_main` after Esc recovery and `eh_agent`; `esphub.patch` maps LittleFS to `data`, limits factory reset to the `nimble_bond` NVS namespace, disables the Meshtastic OTA loader, ports the watchdog/ADC to IDF 5 and backports upstream fix b44ed455 | Cap LoRa-1262 required; 868–923 MHz with region UNSET until chosen; upstream variant already drives PI4IOE5V6408 P0 for the antenna switch; Bluetooth, web server and paxcounter excluded as in upstream's Arduino 3 env; ESP8266SAM and BSEC2 not distributed; Meshtastic owns Wi-Fi; QEMU-simulated boot/storage/serial API/factory reset only, radio/GNSS/keyboard unverified on hardware |

Unlicensed repositories remain excluded by default (for example `wisnc/crub` and `Eun0us/Shell-ESP32` above). Cardputer Mesh Terminal is a deliberate, owner-approved exception to that rule, recorded as such in its README and notices; it does not change the default.

## Flipper ADV: buildable prototype, not a distributable project yet

Candidate: [0xhalloween/Flipper-Zero-ESP32-ADV](https://github.com/0xhalloween/Flipper-Zero-ESP32-ADV/tree/dbf41a745a30833fdf7db36e775446cc8ed5bb66).

A separate, unpublished prototype genuinely built on stock ESP-IDF 5.5.4 and SDK 9.1.0 without PSRAM. Its App image was 1,435,248 bytes. It retains actual Furi core/desktop/GUI, Archive, Clock, About, Snake, Infrared, power and notification—not a recreated demo menu. It deliberately excludes JavaScript/mJS, external FAP execution, patched-WiFi attack apps, unavailable-peripheral menus and unverified resource packs. No device or payload was executed.

The prototype also removes whole-default-NVS erase fallbacks, confines storage to an app-owned SD subtree, uses the actual native POSIX storage graph, fixes native task stack-byte units/input edge handling, and rebuilds official GPL/original artwork. These engineering results do not resolve redistribution permissions.

### Exact permission boundary

The original Flipper GPL rights are **not** dismissed: 1,586 source blobs were matched byte-for-byte to the original GPL-covered repository. The unresolved question concerns the separate ESP32/ADV-specific contributions, not those inherited originals.

Review covered the fork's 27 reachable commits, its parent's 671 commits, all 3 fork README-changing snapshots and 35 parent README-changing snapshots, plus historical root license/notice paths. It did not locate an explicit project-wide grant covering the uncertain new contribution. The current README-removal commit deleted descriptive details, not a license clause. This is an evidence gap, not proof that no permission can exist elsewhere.

Representative contribution blobs still requiring a demonstrated applicable grant:

- ADV board header: `e060a2d42d244922a64402905eb58897f9c7a02e`.
- Native ADV keyboard input: `35032e88e049cae868c1a224b18c6d16ee1d7855`.
- HAL initialization: `227afeb3ad7dee03d9242164bf1f410e459602f7`.

The observed mJS notice also offers GPL-v2/commercial terms without an established compatible GPL3 grant for this integration, so that feature was omitted rather than silently relicensed. This is separate from the permission question for the port additions.

### Required next step

Establish the applicable contribution license/permission or another documented licensing basis, then review the exact selected source/dependency set before registering a publishable project. Author contact was **not** performed. The unpublished prototype remains outside `projects/`: no fake manifest, private-project registration, CI binary artifact or EspHub release is presented as a cleared Flipper integration.

# Meshtastic for Cardputer ADV (EspHub port)

EspHub port of the official Meshtastic firmware **[meshtastic/firmware](https://github.com/meshtastic/firmware/tree/54e0d8d0ab2ff56b3a9ce967e53f79e49af560fb)**, release **v2.7.26.54e0d8d** (commit `54e0d8d0ab2ff56b3a9ce967e53f79e49af560fb`), licensed **GPL-3.0** (`GPL-3.0.txt`). It builds the upstream `m5stack-cardputer-adv` environment (`variants/esp32s3/m5stack_cardputer_adv`, `board_level = release`). This is an unofficial port and is not endorsed by Meshtastic LLC. Meshtastic® is a registered trademark of Meshtastic LLC.

Supported board: **m5stack/cardputer-adv** only.

## What runs

The upstream Meshtastic application: the LoRa mesh stack (routing, channels, PKI/AES encryption, NodeDB), the ST7789 screen UI with the Cardputer ADV TCA8418 keyboard (canned and free-text messages, node list, menus), GPS, telemetry, store-and-forward, range test, serial/TCP phone API, MQTT and the other default modules. The source is upstream code. This port changes only the EspHub integration points listed below.

## Required hardware and radio rules

- **M5Stack Cap LoRa-1262 (U214)**: SX1262 (868–923 MHz, up to +22 dBm) plus an ATGM336H GNSS receiver. The radio pins (NSS G5, SCK G40, MOSI G14, MISO G39, RST G3, DIO1 G4, BUSY G6) and GNSS UART (ESP TX G13, RX G15, 115200 baud) come from the upstream variant.
- **Antenna switch**: on the Cap LoRa-1262 the RF switch is driven by PI4IOE5V6408 pin P0, which must be high. The **upstream variant handles this**: `src/platform/extra_variants/m5stack_cardputer_adv/variant.cpp` (`lateInitVariant()` → `initLoraCap()`) finds the expander at I2C address `0x43` on either bus and sets P0 as a high output. This port does not change that code. The older Cap LoRa868 has no such expander and is not a target of this port.
- **LoRa region**: the default stays **UNSET**, as upstream ships it, and Meshtastic does not transmit until a region is chosen. Select the region and frequency plan that are legal where you operate (for example `EU_868`, `IN`, `KR`, `TW`, `ANZ`, `JP`, `SG_923`). Only plans inside the 868–923 MHz range are usable with this module. You are responsible for local radio regulations.

## EspHub integration

- `main.cpp` checks for a held Esc key and returns to the EspHub Bootloader, then calls `eh_agent_start()` and the app-owned SNTP clock, and finally `meshtastic_main()`. That function runs `initArduino()`, upstream `setup()` and the `loop()` cycle the same way arduino-esp32's `loopTask` does. **Hold Esc at boot to return to EspHub Bootloader.**
- **Wi-Fi is owned by Meshtastic.** Upstream behavior is kept: Wi-Fi is off by default and is configured with `network.wifi_enabled/ssid/psk` over USB serial (`meshtastic --set ...`, Web Serial) or from the on-device menus. When Meshtastic's station gets an IP, `eh_agent` uses it, so EspHub App OTA works. SDK-managed Wi-Fi (`eh_manage_wifi()`) is not started because it would fight Meshtastic's own `WiFi.begin()` calls. If Wi-Fi is off or unconfigured, use Esc at boot to reach the Bootloader, which reconnects to the saved EspHub Wi-Fi.
- **NVS is shared and never erased.** `eh_agent_start()` initializes NVS without erasing it before Arduino's `initArduino()` runs, so Arduino's erase-on-error path is never reached. Upstream's factory reset called `nvs_flash_erase()`. That is replaced by erasing only the `nimble_bond` namespace. Meshtastic's own `meshtastic` Preferences namespace (reboot counter, version) is kept.
- **Filesystem**: Meshtastic's LittleFS (`/prefs`, NodeDB, channels, messages) mounts the EspHub tail partition labeled **`data`** (subtype `littlefs`) instead of upstream's `spiffs`. As upstream does, it formats only a partition that cannot be mounted. No partition table change, prefix migration or separate filesystem image is required.
- **OTA**: EspHub App OTA owns updates. Meshtastic's own OTA loader switch would select `ota_1`, which on EspHub is `launcher_b`. It is disabled because `MeshtasticOTA::getAppPartition()` returns no partition, so an admin OTA request fails cleanly. Install `app.bin` only through EspHub App OTA, which uses the device's actual partition table.
- **Battery ADC**: upstream reads the battery through IDF 4.4's legacy `adc1_*`/`esp_adc_cal` driver. On IDF 5 that driver aborts at boot when Arduino 3's oneshot ADC (`analogReadResolution`, also used by upstream) is linked. On IDF 5 the battery is read with `analogReadMilliVolts()` on the same pin and with the same `ADC_MULTIPLIER`.
- **Watchdog**: IDF 5 starts the task watchdog before `app_main`. The upstream 90 s Meshtastic watchdog is applied with `esp_task_wdt_reconfigure()` and keeps the configured idle-task checks.

## Build equivalence (PlatformIO → ESP-IDF)

At this commit upstream builds the ESP32-S3 envs with **Arduino-ESP32 2.0.17** (`platformio/espressif32@6.13.0`, IDF 4.4). The repository requires stock ESP-IDF 5.5.4. This port therefore uses **arduino-esp32 3.3.13 as an IDF component**, as `userdemo-plus` already does. The user explicitly requested this exception to the repository's native-only scope. `meshtastic_core/` is the shared build that `meshtastic-adv` reuses:

- `meshtastic_core/CMakeLists.txt` fetches the upstream archive (SHA-256 pinned), applies `esphub.patch`, and compiles `src/` with the env's `build_src_filter` (`-<platform/portduino|nrf52|stm32wl|rp2xx0>`, `-<graphics/niche>`, `-<mesh/eth|raspihttp>`). It adds every `build_flags` macro from `[env]`, `[arduino_base]`, `[esp32_common]` and the Cardputer ADV env (RadioLib/module exclusions, `MAX_THREADS=40`, `-include mbedtls/error.h`, `-Os`, `-std=gnu++17`, the variant include). It also adds the `bin/platformio-custom.py` macros (`APP_VERSION=2.7.26.54e0d8d`, `APP_VERSION_SHORT`, `APP_ENV=m5stack-cardputer-adv`, `APP_REPO=meshtastic/firmware`, `userPrefs.jsonc`). `BUILD_EPOCH` is fixed to the commit date (2026-06-23 UTC) instead of the build day, so builds are reproducible.
- `meshtastic_core/deps.cmake` lists **67 of the env's 68 lib_deps** at their upstream refs (all except ESP8266SAM, see below), each with a SHA-256. PlatformIO-registry packages (Crypto 0.4.0, XPowersLib 0.3.3, ClosedCube OPT3001 1.1.2) use their immutable registry archives. Libraries compile with PlatformIO's layout rules (`src/` recursive, or root + `utility/`). `-flto` is not used, because IDF links with section GC instead.
- `meshtastic_core/arduino_usb.cmake` reproduces the board's `ARDUINO_USB_MODE=1` and `ARDUINO_USB_CDC_ON_BOOT=1`, so `Serial` (the Meshtastic serial API and logs) is the USB Serial/JTAG port.
- `extra_scripts/esp32_*.py` only produce manifests, the littlefs image and the partition table, so they have no compile-time equivalent here.

### Deliberate differences from upstream

| Upstream | This port | Reason |
|---|---|---|
| NimBLE-Arduino 1.4.3 Bluetooth phone API | **Not included** (`MESHTASTIC_EXCLUDE_BLUETOOTH`) | NimBLE-Arduino 1.4 targets Arduino 2.x/IDF 4.4. Upstream's own Arduino 3.x env (`esp32c6_base`) excludes Bluetooth the same way. Use USB serial, Meshtastic Wi-Fi (TCP API/MQTT) or the on-device UI. |
| `esp32_https_server` web UI | Not included (`MESHTASTIC_EXCLUDE_WEBSERVER`, `-<mesh/http>`) | It depends on IDF 4.4's removed OpenSSL wrapper. Upstream's Arduino 3.x env excludes it too. |
| libpax paxcounter | Not included (`MESHTASTIC_EXCLUDE_PAXCOUNTER`) | Same Arduino 3.x exclusion as upstream. |
| Bosch BSEC2 (BME680 IAQ) | Adafruit_BME680 2.0.6 (upstream's `environmental_extra_no_bsec`) | BSEC2 is proprietary and not GPL-compatible. Upstream code selects the open driver automatically through `__has_include`. |
| ESP8266SAM 1.1.0 text-to-speech (`AudioThread::readAloud`) | Not included; `readAloud` is a no-op | Its README states the code cannot be put under any open-source license. RTTTL ringtones and alerts still use ESP8266Audio (GPL-3.0). |
| Meshtastic OTA loader in `ota_1` | Disabled | EspHub Launcher slot; EspHub App OTA owns updates. |
| `MessageStore::clearAllMessages()` holds `spiLock` while `SafeFile` takes it again | Upstream fix [b44ed455](https://github.com/meshtastic/firmware/commit/b44ed4552f0072b2318e4e650289ff12d6b9a101) (#10809) backported | Found in the QEMU simulation below: a client factory reset (or clearing messages) deadlocked the main loop at this commit. Upstream fixed it after 2.7.26. |

## Install

Install the CI `app.bin` with normal EspHub App OTA. Do not use IDF `app-flash`, which can target Launcher A. The release `app.bin` is about 2.06 MiB, roughly 52% of the 4 MiB `app` slot at `0x220000` on the repository's default table (exact size in the CI build log). The app must fit the device's current app slot (4 MiB at `0x220000` on the repository's default table).

## Verification status

Build success is **not** hardware acceptance. Verified: none on hardware. QEMU simulation (below) covers boot, storage, NVS handling, the serial API and the on-screen UI only.

### QEMU simulation

`qemu/` builds a simulation-only variant of this exact source and boots it on Espressif QEMU (`esp32s3`, IDF v5.5.4) with the repository's 8 MB partition table and the app in the `app` slot at `0x220000`. The release build never compiles `qemu/`. The variant routes Arduino `Serial` to UART0, mirrors the ST7789 pixel stream to QEMU's virtual panel, delivers keys through the GDB stub instead of the TCA8418, and stubs the SAR ADC calibration, RMT and I2S writes that QEMU does not model. The images in `images/` are captures from this simulation.

```sh
# from the repository root, with ESP-IDF v5.5.4 exported
python3 projects/meshtastic/qemu/simulate.py --qemu qemu-system-xtensa --out /tmp/mt-sim [--script steps.json] [--pty]
```

Checked in simulation:

- Boot through upstream `setup()` into the main loop with `eh_agent` started. Free heap after setup is about 111 KB, without PSRAM, Wi-Fi or a radio.
- First boot formats a blank `data` partition (1,966,080 bytes) and writes `/prefs`. A LittleFS that already holds another app's file mounts without reformatting, and that file survives.
- The welcome popup, then the "Set the LoRa region" picker (region starts UNSET). Choosing EU_868 saves `/prefs/config.proto` and reboots, and the region and reboot counter persist across both software reset and cold boot. Home, Messages, node list and menu frames respond to keys.
- The official `meshtastic` Python CLI (2.7.11) talks to the node over the serial API: `--info` reports `hwModel M5STACK_CARDPUTER_ADV`, `pioEnv m5stack-cardputer-adv`, firmware `2.7.26.54e0d8d`, `hasBluetooth false`.
- `--factory-reset-device` with NVS pre-seeded with EspHub-style keys: `/prefs` is rewritten with defaults, the device reboots, the `nimble_bond` entry is gone, and the other namespaces (including Meshtastic's reboot counter) and the other app's LittleFS file remain. Before the backported upstream fix this request deadlocked.
- The task watchdog is configured as upstream intends: `TIMG0` stage 0 at 90 s with `trigger_panic`, main task subscribed. QEMU did not fire it during the deadlock above, so watchdog recovery itself is a hardware check.

Not covered by simulation: QEMU has no SX1262 (the expected "Critical fault #3" no-radio screen appears behind popups), GNSS, TCA8418 keyboard, ES8311 audio, battery ADC, Wi-Fi or USB model, and the Esc probe reads as held because QEMU returns 0 for every GPIO input (the launcher slots are empty in the simulation image, so boot continues).

### Hardware checks still required

The following need hardware checks: Esc return to Bootloader; ST7789 display and TCA8418 keyboard input; PI4IOE5V6408 RF switch and SX1262 TX/RX, ACK and encryption with a legal region; ATGM336H GNSS fix; ES8311 audio/RTTTL; battery ADC; LittleFS persistence on `data`; Meshtastic Wi-Fi, TCP API and MQTT; `eh_agent` OTA coexistence and heap headroom without PSRAM; task-watchdog recovery from a hang; and the USB Serial/JTAG serial API with the Meshtastic CLI (the simulation uses UART0).

## License

Meshtastic firmware is GPL-3.0 (`GPL-3.0.txt`). The integration files in this directory (`main.cpp`, `meshtastic_core/`) are GPL-3.0-or-later. Keep source, patch and notices available with any binary redistribution. Do not relicense this application as MIT merely because the host repository is MIT. Dependency licenses are in `THIRD_PARTY_NOTICES.md`.

# Cardputer Mesh Terminal (Cardputer ADV)

EspHub port of [dfanx/Cardputer-Mesh-Terminal](https://github.com/dfanx/Cardputer-Mesh-Terminal/tree/f95938be302ea8aa3c262db4f9c5a66ae20c01fe) at commit `f95938be302ea8aa3c262db4f9c5a66ae20c01fe` (main, 2026-09-05; latest tag `v1.1.0`) for **`m5stack/cardputer-adv` only**.

> **License status: upstream has no license.** The pinned upstream repository contains no LICENSE file and its README makes no grant, so by default all rights are reserved by its author. This port exists because the repository owner explicitly decided to integrate it after being told so. It is **not** described here as licensed, open source or authorized by the upstream author, and no license is invented for upstream code. The upstream author was not contacted. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## What it is

An experimental off-grid group terminal for the M5Stack **Cap LoRa-1262** (SX1262 + ATGM336H GNSS). The upstream application is compiled from its pinned source, not rewritten:

- callsign (1–8 `A–Z 0–9 - _`) and shared 4-digit group PIN pairing; the PIN derives the group id, channel and sync word, and an AES-128-GCM key;
- canned phrases (optionally overridden by `/message.txt` on microSD) and free alphanumeric text;
- GNSS beacons and a teammate radar (bearing/distance from both ends' coordinates; no compass);
- push-to-talk **Codec2 700C** voice clips of up to 2.2 s, one LoRa packet each (record with `Space`, play with `Enter`);
- controlled mesh relay, direct-neighbour delivery ticks, and an RSSI-trend find mode (`F`);
- message and voice history persisted in flash.

It is not a PLB, satellite messenger or certified rescue device; upstream's own safety warnings apply.

### Antenna safety check

**Never transmit without an antenna**: M5Stack warns that operating the radio without one can permanently damage the module. Upstream keeps transmit **off after every boot**. After the PIN, an "antenna safety check" asks for confirmation: `Y` enables transmit; `N` or `Esc` keeps the device receive-only (text, canned messages, voice, beacons and relaying are all suppressed). `A` on the main screen re-runs the check. The SX1262 cannot detect an antenna; only the operator can confirm it. This behaviour is unchanged by the port.

## Preview images

`images/` holds **simulated previews, not photos of hardware**. `preview/render_previews.sh` fetches the pinned upstream archive and compiles upstream's unmodified `src/ui/terminal_ui.cpp` (with `src/core`) on the host against M5GFX 0.3.0's in-memory sprite engine and its `efontTW_12` font; `preview/render_previews.cpp` feeds illustrative sample data (PIN `2468`, three teammates, a voice clip, an RSSI trend) into upstream's `TerminalUi` and saves each 240×135 frame at 3×. The pixels come from upstream's drawing code; nothing ran on a Cardputer, and no radio, GNSS or audio was exercised. Shown: home radar (cover), incoming voice clip, canned-message menu, find mode and the antenna safety check.

Regenerate with `projects/mesh-terminal/preview/render_previews.sh <path to M5GFX 0.3.0 src/>`.

## Hardware

- M5Stack Cardputer ADV (ESP32-S3, 8 MB flash, no PSRAM).
- **Required:** M5Stack Cap LoRa-1262 (U214) with a correctly tuned antenna for the band below. Its RF switch sits behind the PI4IOE5V6408 I/O expander (I2C 0x43 on SDA G8 / SCL G9); upstream drives expander **P0 high** before `radio.begin()` (`src/platform/radio_service.cpp`). LoRa SPI: NSS G5, SCK G40, MOSI G14, MISO G39, RST G3, DIO1 G4, BUSY G6. GNSS UART 115200 8N1 on ESP RX G15 / TX G13. The older Cap LoRa868 without the expander is not targeted.
- **Optional:** microSD (FAT) for `/message.txt` (UTF-8, ≤ 9 lines, ≤ 80 bytes each). Without a card, built-in phrases are used. History does not use the card.

## Radio region and parameters

Upstream builds with `-DCMT_REGION_TW=1`, but no source reads that macro. The channel plan is hard-coded in `src/core/channel_plan.cpp`: **14 channels, 920.125–922.725 MHz in 200 kHz steps** (the PIN selects one), 125 kHz bandwidth, SF9, CR 4/7, 12-symbol preamble, **14 dBm**, CAD with 50–200 ms random back-off. Upstream calls this its Taiwan development profile and states it is an engineering default, not a regulatory or type-approval conclusion. Every channel lies inside the Cap LoRa-1262's 868–923 MHz range (the top channel's 125 kHz occupancy ends at 922.7875 MHz).

The port does not change the region, frequency, power or duty behaviour, and adds no region selector. **Confirm that this band and power are permitted where you operate before enabling transmit.** All devices in a group must run the same channel plan (upstream firmware and this port derive identical channels, sync words and keys from the same PIN).

## EspHub integration

- `main.cpp` samples Esc for the EspHub Bootloader, starts `eh_agent`, enables **SDK-managed Wi-Fi** (`eh_manage_wifi()`; upstream has no Wi-Fi code) and app-owned SNTP (`cardputer_start_clock()`), then calls `mesh_terminal_main()`.
- **Arduino as an ESP-IDF component (user-requested exception).** Upstream is a PlatformIO/Arduino project (`espressif32@6.12.0`, arduino-esp32 2.x on IDF 4.4). It is built here with `espressif/arduino-esp32` **3.3.13** as an IDF component on stock IDF 5.5.4, following `userdemo-plus`. `CONFIG_AUTOSTART_ARDUINO=n`; `mesh_terminal_native/esphub_entry.cpp` runs upstream's unchanged `setup()`/`loop()` (`src/main.cpp`) on a `loopTask` with upstream's 32 KiB stack (`SET_LOOP_TASK_STACK_SIZE`, needed for Codec2). Arduino library selective compilation keeps only SPI, Wire, FS, SD, LittleFS and Preferences.
- **Shared NVS is never erased.** Arduino's `initArduino()` is deliberately not called because it erases the whole default NVS partition on `ESP_ERR_NVS_NO_FREE_PAGES`/`NEW_VERSION_FOUND`; `eh_agent_start()` has already initialized NVS without erasing it. Upstream stores callsign, PIN, node id and counters with `Preferences` in its own `cmt` namespace (keys `uid`, `pin`, `node`, `msg`, `seq`, `seqday`) and contains no NVS erase or `Preferences::clear()`.
- **Esc does not conflict.** EspHub samples the Esc key once, at the very start of `app_main()` before the app starts. Upstream uses `` ` ``/Esc only as an in-app back key (and `Fn`+Esc on the free-text screen); it never samples keys at boot. Holding Esc while powering on returns to the EspHub Bootloader; pressing it later is handled by the app.
- Upstream's diagnostic `Serial` output stays on UART0 (GPIO43/44, the ESP-IDF primary console). Upstream's `ARDUINO_USB_CDC_ON_BOOT`/`ARDUINO_USB_MODE` flags are intentionally not set, so Arduino's HWCDC driver does not take over the USB Serial/JTAG port. Upstream does not log positions or voice.
- Install `app.bin` through normal EspHub App OTA, which resolves the device's actual partition table. No prefix migration, custom partition table or `app-flash` is used.

## History storage: EspHub `data` partition instead of `logfs`

Upstream's custom table drops OTA and gives a 4.9 MB `logfs` partition to history. EspHub devices keep A/B Launchers and an app slot, so this port mounts the device's existing tail **`data`** LittleFS partition (subtype `0x83`) instead, under `/cmt/` (`/cmt/msg.log`, `/cmt/v/*.c2`). On the reference device layout (`app` 4 MiB at `0x220000`), `data` is **1.875 MiB, about 38% of upstream's 4.9 MB**, so fewer voice clips are retained. Upstream's policy is unchanged: the text log rotates at its own 384 KiB cap, and only the **oldest voice clips** are evicted to keep 128 KiB free; text is never evicted for space. Newly provisioned devices may have a different tail size.

`data` outlives app installs and another app may have left data there. The port therefore mounts it first without formatting; it formats on mount failure only when the partition is **fully erased or already carries a LittleFS superblock**. Any other content (for example a raw store from another app) is left untouched and history stays in RAM for that session, with upstream's own "history storage unavailable" notice. Files written by another app in the same LittleFS are not deleted.

Alternatives considered and not taken:

- **microSD history:** upstream treats the card as optional and only reads `/message.txt`; moving history there would make persistence depend on a card and diverge from upstream's design.
- **Larger flash history:** a user can enlarge `data` by shrinking the app slot in the EspHub Bootloader (`ota_resize_app`, or `ota_set_layout` as Doom ADV documents). This is a manual, device-level choice: **every size change destroys all LittleFS files**, and the app slot must stay larger than this `app.bin`. Nothing in this project changes the layout.

## Source changes

All changes to upstream are in `mesh_terminal_native/esphub.patch`:

1. `src/platform/message_store.cpp`: mount `data` instead of `logfs`, keep history under `/cmt/`, and add the format guard above.
2. `src/platform/mbedtls_crypto.cpp`: Mbed TLS 3.x (IDF 5.5) removed the context-based `mbedtls_pkcs5_pbkdf2_hmac()`; the call is replaced by `mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256, …)`, which derives the identical PBKDF2-HMAC-SHA256 group key (10,000 iterations, same salt), preserving interoperability with upstream devices.

Everything else — UI, radio, GNSS, audio/Codec2, routing, crypto framing and storage policy — is upstream source. Upstream's build flags `CMT_REGION_TW=1`, `CMT_ENABLE_VOICE=1`, `CODEC2_MODE_EN_DEFAULT=0` and `CODEC2_MODE_700C_EN=1` are kept.

## Pinned sources

`mesh_terminal_native/CMakeLists.txt` fetches SHA256-checked archives; upstream's PlatformIO-only Arduino libraries are compiled inside that component so they see the same `-DARDUINO` mode as the app.

| Source | Version / commit | Archive SHA256 |
| --- | --- | --- |
| dfanx/Cardputer-Mesh-Terminal | `f95938be302ea8aa3c262db4f9c5a66ae20c01fe` | `d5c8f527281287bddb099497d65db27a33553ddc652641883c27b4ef10505d9d` |
| m5stack/M5Cardputer | 1.1.1, `e0232804763d3e42d7e9be90e43cf6e1c9e7565b` | `6f9f80a019c9362f0f432e43e4a778786c429c1baa1d1cf6ffda468874896ef7` |
| jgromes/RadioLib | 7.7.1, `034126ef3b5305394d1e4e14a5049482ec10c1c4` | `370958665091c12c45d510018c418638ccc62e926206e971e30b96e0e26243ad` |
| mikalhart/TinyGPSPlus | 1.1.0, `c093432911f5e1a2f54844976d3a14ec212f2403` | `5c6bdea9ea489eb5e5c175f6431d0595dd8b9877d7723b7b15f6c42f775692a7` |
| sh123/esp32_codec2_arduino | 1.0.7, `15a27e1e7531f7f3f1c82deadbef6c4372f41d76` | `1f2c9d68ed8bb344fa038d1da604b28f0ac2c42330c7066124921561c546162a` |

IDF component manager dependencies (`mesh_terminal_native/idf_component.yml`): `espressif/arduino-esp32` 3.3.13, M5Unified 0.3.0 (`96576a14`) and M5GFX 0.3.0 — the versions already used by this repository — instead of upstream's M5Unified 0.2.19 / M5GFX 0.2.26. The Cardputer ADV ES8311 speaker/microphone enable sequences and the microphone gain formula (`magnification / (over_sampling × 2)`) that upstream's audio tuning relies on are identical in both versions; 0.3.0 reworked the capture task's buffering. `z3t0/IRremote` from upstream's `lib_deps` is not linked: no upstream source uses it.

## Build

With ESP-IDF v5.5.4 exported, from the repository root:

```sh
npm run validate
npm test
python3 scripts/build.py --project mesh-terminal --board m5stack/cardputer-adv --out dist
```

## Verification and gaps

- **Build:** `scripts/build.py --project mesh-terminal --board m5stack/cardputer-adv` on stock ESP-IDF **v5.5.4** with EspHub SDK **v9.1.0** (no PSRAM) succeeds. `app.bin` is **1,973,536 bytes** (SHA256 `1b02bec6ec3464cad548ecf446861850abd4b71c8a1aedce146eae1e351aad07`), about 47% of the reference device's 4 MiB `app` slot at `0x220000`; the builder's image-header, chip-id and SDK-version checks pass. The PR's GitHub Actions `Projects` build (`espressif/idf:v5.5.4` container) produced 1,973,392 bytes from the same sources; embedded build paths account for the small difference. IDF's generic size report warns that the image exceeds the 1 MiB **launcher** slots; that is expected for an application and is why IDF's `app-flash` must not be used.
- **Linked features:** the ELF contains Codec2 700C (`codec2_create`, `codec2_encode_700c`), so voice is not silently compiled out by upstream's `__has_include(<codec2.h>)` guard; RadioLib `SX1262`, TinyGPSPlus, M5Unified's `PI4IOE5V6408_Class`, Arduino LittleFS/SD/Preferences and `mbedtls_pkcs5_pbkdf2_hmac_ext`. It links neither `initArduino()` nor any `nvs_flash_erase*` function.
- **Memory:** the link map reports about 107 KB of static internal DRAM and about 235 KB left for the heap before runtime allocations (Wi-Fi, TLS/MQTT, the 32 KiB `loopTask`, Codec2 state and the 64,800-byte frame buffer). That margin is tight and unmeasured on hardware; `CONFIG_MBEDTLS_DYNAMIC_BUFFER` and 6 static Wi-Fi RX buffers are set as in `userdemo-plus` to leave more headroom.
- **Format guard:** `tests/mesh-terminal-storage.test.js` compiles the exact `dataFormatAllowed()` text from `esphub.patch` against a fake partition API. A blank 1.875 MiB partition or a LittleFS superblock in block 0 or 1 allows formatting; foreign bytes at the start or end, a misplaced magic, a too-small or missing partition and read errors refuse it. The test also checks that the first mount does not format.
- **Upstream unit tests:** upstream's 22 native Unity tests (`test/test_core`, covering `src/core`: channel plan, wire/secure framing with a test cipher, fragmentation, routing, sequence tracking, geo and voice DSP) were compiled with host g++ 13 (`-std=c++17 -Wall -Wextra -Wshadow`) and pass: `22 Tests 0 Failures`. They do not exercise the patched platform files.
- **Repository checks:** `npm run validate` and `npm test` pass, including the entrypoint harness (Esc check, then `eh_agent_start()`, `eh_manage_wifi()`, `cardputer_start_clock()`, then `mesh_terminal_main()`).

**Not verified on hardware** (no device was flashed): LoRa TX/RX, CAD back-off, ACK ticks, relay and find mode; PI4IOE5V6408 RF-switch control; GNSS fix, CASIC configuration and radar; microphone capture, Codec2 encode/decode quality, speaker output and ES8311 power sequencing with M5Unified 0.3.0; keyboard mapping on M5Cardputer 1.1.1; microSD phrase loading; LittleFS mount, format guard and history eviction on a real `data` partition; Preferences persistence; CPU 240/80 MHz idle switching alongside SDK-managed Wi-Fi; heap headroom with Wi-Fi + EspHub agent + Codec2 + the 64,800-byte frame buffer (upstream falls back to direct drawing if that allocation fails); Esc return to the Bootloader; and over-the-air interoperability with devices running upstream firmware.

## License

Upstream Mesh Terminal code carries **no license grant** (see the notice at the top). The linked third-party components keep their own licenses: `sh123/esp32_codec2` is declared **GPL-3.0** (`GPL-3.0.txt`; its Codec2 sources carry LGPL-2.1 headers) and is statically linked for voice, exactly as upstream's default build does; arduino-esp32 and TinyGPSPlus are LGPL-2.1; RadioLib, M5Unified, M5GFX and M5Cardputer are MIT. Details and obligations are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and `licenses/`. The repository's MIT license covers only the EspHub integration files written here (`main.cpp`, `mesh_terminal_native/esphub_entry.cpp`, build files and docs), not upstream code.

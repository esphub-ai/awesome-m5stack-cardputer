# Cardputer ADV native migration status

Source review and implementation date: 2026-12-01. Scope is the source-visible, non-Arduino candidates from the M5Burner audit, after Doom ADV was merged. Build verification is not hardware acceptance.

## Integrated application sources

| Project | Source integration | Important conditions |
|---|---|---|
| [M5Gemini](../projects/m5gemini/README.md) | Original native Gemini Live application, keyboard/audio/HAL | Own API key and supported model; original replacement alerts/art; concurrent streaming/SDK heap needs measurement |
| [M5Tuna](../projects/m5tuna/README.md) | Original native tuner and real Q DSP implementation | ADV microphone/pitch accuracy and SDK coexistence need hardware validation |
| [Plai](../projects/plai/README.md) | Original native Meshtastic/LoRa communicator | SX1262 LoRa CAP + microSD; replaced unverified stock media; radio region/operation unverified |
| [MicroPython Shell](../projects/micropython-shell/README.md) | Actual v1.27.0 engine, original Shell/editor/ST7789/WLAN | Documented Unix/1970 Python epoch, replacement font, no unused Bluetooth; safe existing-volume mount and no-PSRAM heap need hardware validation |

All four build as native ESP-IDF applications with SDK v9.1.0. They keep Esc recovery, actual-device-table App OTA and shared NVS; no prefix migration, Arduino fallback or fake substitute application is added. Their real project IDs are registered as private integration drafts. Source pins, licenses, media provenance and verification boundaries are in each project directory.

Official UserDemo and Xiaozhi already have integrations here and are not duplicated. Arduino projects remain outside this migration policy.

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

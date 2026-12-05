# awesome-m5stack-cardputer

EspHub projects and firmware examples for the **M5Stack Cardputer** series (`m5stack/cardputer`, `m5stack/cardputer-adv`).

## On EspHub

[EspHub](https://esphub.ai) gives coding agents such as Claude Code, Codex, and Cursor MCP tools to build, wirelessly OTA-flash, roll back, and remotely access ESP32 boards. The projects in this repository are published to the EspHub catalog and can be installed over the air.

- **Board pages:** [M5Stack Cardputer](https://esphub.ai/boards/m5stack/cardputer) · [M5Stack Cardputer-Adv](https://esphub.ai/boards/m5stack/cardputer-adv)
- **Project pages:** [USB of Babel](https://esphub.ai/projects/usb-of-babel) · [BreezyBox](https://esphub.ai/projects/breezybox) · [CARDSTICK AI](https://esphub.ai/projects/cardstick-ai) · [Doom ADV](https://esphub.ai/projects/doom-adv) · [Cardputer-Adv Factory Demo](https://esphub.ai/projects/cardputer-adv-factory-demo) · [lorascout LoRa Coverage Mapper](https://esphub.ai/projects/lorascout-lora-coverage-mapper) · [M5Gemini](https://esphub.ai/projects/m5gemini) · [M5MonsterC5 Companion](https://esphub.ai/projects/m5monsterc5-companion) · [M5Tuna](https://esphub.ai/projects/m5tuna) · [Cardputer Mesh Terminal](https://esphub.ai/projects/cardputer-mesh-terminal) · [Meshtastic](https://esphub.ai/projects/meshtastic) · [Plai](https://esphub.ai/projects/plai) · [RuView Wi-Fi CSI Node](https://esphub.ai/projects/ruview-wi-fi-csi-node) · [SecTrustKey](https://esphub.ai/projects/sectrustkey) · [Cardputer-Adv Sky & RF Deck](https://esphub.ai/projects/cardputer-adv-sky-rf-deck) · [Cardputer 8-Bit Tape Loader](https://esphub.ai/projects/cardputer-8-bit-tape-loader) · [Cardputer-Adv UserDemo Plus](https://esphub.ai/projects/cardputer-adv-userdemo-plus) · [Xiaozhi Adv Car](https://esphub.ai/projects/xiaozhi-adv-car) · [Xiaozhi Cardputer](https://esphub.ai/projects/xiaozhi-cardputer) · [Xiaozhi AI Voice Assistant](https://esphub.ai/projects/xiaozhi-ai-voice-assistant)
- **Compare:** [ESP32-S3 boards with display](https://esphub.ai/boards/best/esp32-s3-display) · [ESP32 boards for voice & AI assistants](https://esphub.ai/boards/best/esp32-voice-ai) · [Battery-powered ESP32 boards](https://esphub.ai/boards/best/esp32-battery)
- **Browse:** [All M5Stack boards](https://esphub.ai/boards/m5stack) · [All ESP32 boards](https://esphub.ai/boards) · [All projects](https://esphub.ai/projects)

## Supported Boards

| Board ID | Model | SoC | Flash | `m5_board_id` |
|---|---|---|---|---|
| `m5stack/cardputer` | M5Stack Cardputer | `esp32s3` | 8 MB (Quad) | `14` |
| `m5stack/cardputer-adv` | M5Stack Cardputer-Adv | `esp32s3` | 8 MB (Quad) | `24` |

## Projects

| Slug | Name | Boards | EspHub Project ID |
|---|---|---|---|
| `babel-usb` | [USB of Babel virtual MTP drive](projects/babel-usb/README.md) | `m5stack/cardputer-adv` | `3a7b00de-39fd-45b1-b644-e25f986b9d77` |
| `baitnswitch` | [BaitnSwitch RCM payload injector](projects/baitnswitch/README.md) | `m5stack/cardputer-adv` | `7d8c2891-cbfb-47e1-8fa6-f45db3dc194f` |
| `breezybox` | [BreezyBox Unix-style shell](projects/breezybox/README.md) | `m5stack/cardputer`, `m5stack/cardputer-adv` | `e4d80e6b-e999-4ffe-8c93-9f2c54eef6f0` |
| `cardstick-ai` | [CARDSTICK AI voice & text assistant (own API key)](projects/cardstick-ai/README.md) | `m5stack/cardputer`, `m5stack/cardputer-adv` | `a289eb0e-9c9c-495e-8100-430e7d9e2cea` |
| `doom-adv` | [Doom ADV (bring your own converted IWAD)](projects/doom-adv/README.md) | `m5stack/cardputer-adv` | `b21050c8-3a40-492a-8bd3-84df3aa906bb` |
| `factory-demo` | Cardputer-Adv Factory Demo | `m5stack/cardputer-adv` | `2ee57a62-f7c0-4a27-88ef-1b516c2c3a4e` |
| `lorascout` | [lorascout LoRa coverage mapper (Cap LoRa-1262 + GNSS + microSD)](projects/lorascout/README.md) | `m5stack/cardputer-adv` | `11fe526c-81e3-4365-b745-e857728035a4` |
| `m5gemini` | [M5Gemini Live voice assistant (own API key)](projects/m5gemini/README.md) | `m5stack/cardputer-adv` | `c8553cc5-8db8-46b7-a12f-24de739d1685` |
| `m5monsterc5` | [M5MonsterC5 Companion (JanOS UI)](projects/m5monsterc5/README.md) | `m5stack/cardputer`, `m5stack/cardputer-adv` | `8b9246cb-53bc-48ad-b7e7-82c6305d4e79` |
| `m5tuna` | [M5Tuna chromatic tuner](projects/m5tuna/README.md) | `m5stack/cardputer-adv` | `4b54025e-4367-429b-893d-8694b409c2d4` |
| `mesh-terminal` | [Cardputer Mesh Terminal LoRa group messenger (Cap LoRa-1262, upstream unlicensed)](projects/mesh-terminal/README.md) | `m5stack/cardputer-adv` | `c3b78869-f37a-420d-a688-e31d84880181` |
| `meshtastic` | [Meshtastic official firmware (Cap LoRa-1262)](projects/meshtastic/README.md) | `m5stack/cardputer-adv` | `d5e15082-1c09-41b1-aa5c-c29bf8dce0f2` |
| `plai` | [Plai LoRa messenger (SX1262 CAP + microSD)](projects/plai/README.md) | `m5stack/cardputer-adv` | `030935f4-7a58-4e53-a42c-eeb8aaa5f977` |
| `ruview-csi` | RuView Wi-Fi CSI Node | `m5stack/cardputer`, `m5stack/cardputer-adv` | `cb4b9518-4499-47bb-b5c4-ca9911f432a1` |
| `sectrustkey` | [SecTrustKey FIDO2/OpenPGP/PIV/TOTP security key](projects/sectrustkey/README.md) | `m5stack/cardputer-adv` | `f8752dfe-776f-4dd5-8ef0-a5c07034dc17` |
| `sky-rf-deck` | Cardputer-Adv Sky & RF Deck | `m5stack/cardputer-adv` | `ec3a0276-81d6-4742-95f2-d55685e0061f` |
| `tape-loader` | Cardputer 8-Bit Tape Loader | `m5stack/cardputer`, `m5stack/cardputer-adv` | `dbb0e03f-d6fe-4e06-86dc-a77bb761c3cf` |
| `userdemo-plus` | Cardputer-Adv UserDemo Plus | `m5stack/cardputer-adv` | `72e30690-66ae-48e8-be21-1cd6d1cfded5` |
| `xiaozhi` | Xiaozhi AI Assistant | `m5stack/cardputer-adv` | `a75642a4-3cf4-4cd9-aace-cf740ed79418` |
| `xiaozhi-adv-car` | Xiaozhi Adv Car | `m5stack/cardputer-adv` | `27446f32-982e-467b-92e6-83ee89507e3d` |
| `xiaozhi-cardputer` | Xiaozhi Cardputer | `m5stack/cardputer` | `ee854148-8baf-4ca4-acda-a7520f546d84` |

## Manually Entering EspHub Bootloader

Normally, an online device switches into **EspHub Bootloader** mode wirelessly via EspHub (`bootloader_enter`). If the device is offline—for example, moved to a new Wi-Fi network or running an app unable to reach EspHub—every project in this repository supports a **physical boot-key trigger** in `common/app/main/cardputer_bootloader.h`.

### M5Stack Cardputer & Cardputer-Adv
1. Press and **hold the top-left `Esc` (`` ` / ~ ``) key** on the keyboard.
2. While holding `Esc`, **flip the power switch ON** or **short-press `RST`**.
3. Keep holding `Esc` for **~1.5 seconds**, then release.

At the very start of `app_main()` (before Wi-Fi, display, or app initialization), the firmware samples the `Esc` key once:
- If **not pressed**, it restores the keyboard configuration and continues startup without the software debounce delay or a background task.
- If **held for ~50 ms**, it initializes NVS, selects the Launcher and reboots into **EspHub Bootloader** mode, where the device reconnects to your saved Wi-Fi or opens the `EspHub-XXXX` setup hotspot.
- On Cardputer-Adv, it prefers the recorded Launcher slot. If that record is missing, it tries `launcher_a` first. A missing slot or an invalid image allows the other slot to be tried.

### EspHub Bootloader vs. ROM Boot Mode (Download Mode)

Do not confuse **EspHub Bootloader** with the ESP32-S3 hardware **Boot Mode (ROM Download Mode)**:

| Aspect | **EspHub Bootloader (Launcher Mode)** | **ROM Boot Mode (Download Mode)** |
|---|---|---|
| **What runs** | EspHub Launcher firmware (`launcher_a` / `launcher_b` in flash) | ESP32-S3 built-in mask ROM (`waiting for download`) |
| **How to enter** | **Wireless:** EspHub `bootloader_enter`<br>**Physical:** Hold keyboard **`Esc` (`` ` ``)** + power on / press `RST` (~1.5 s) | Hold side **`G0` button** (GPIO 0 strapping pin) + power on / press `RST` while connected over USB |
| **Primary use** | **Wireless OTA** app/bootloader updates, partition layout changes, and local Wi-Fi recovery (`EH-WIFI` over USB serial or `EspHub-XXXX` hotspot) | **USB flashing with `esptool`** — only needed for first-time EspHub initialization or recovering a corrupted/non-booting flash |
| **Data & Wi-Fi preserved** | **Yes** — keeps device identity and saved Wi-Fi credentials in NVS | Depends on `esptool` flags (`--erase-all` wipes all flash and NVS) |
| **How to exit** | Install or start an app via EspHub (`ota_install` / `bootloader_exit`) | Power-cycle or press `RST` without holding `G0` |

## Third-party licensing

The repository's MIT license covers its original integration code, not all fetched
applications or game data. See [Doom ADV's notices](projects/doom-adv/THIRD_PARTY_NOTICES.md)
for the GPL engine and separate asset requirements. Doom ADV does **not** bundle a WAD.
The native [M5Gemini](projects/m5gemini/THIRD_PARTY_NOTICES.md),
[Meshtastic](projects/meshtastic/THIRD_PARTY_NOTICES.md),
[M5Tuna](projects/m5tuna/THIRD_PARTY_NOTICES.md),
[Plai](projects/plai/THIRD_PARTY_NOTICES.md),
[CARDSTICK AI](projects/cardstick-ai/THIRD_PARTY_NOTICES.md),
[SecTrustKey](projects/sectrustkey/THIRD_PARTY_NOTICES.md),
[BreezyBox](projects/breezybox/THIRD_PARTY_NOTICES.md),
[BaitnSwitch](projects/baitnswitch/THIRD_PARTY_NOTICES.md),
[M5MonsterC5 Companion](projects/m5monsterc5/THIRD_PARTY_NOTICES.md) and
[USB of Babel](projects/babel-usb/THIRD_PARTY_NOTICES.md) integrations preserve
their respective MIT, GPL, AGPL, and CC BY-SA grants and dependency notices.
The user-requested Arduino-as-component port of [lorascout](projects/lorascout/THIRD_PARTY_NOTICES.md)
keeps its MIT grant and the LGPL-2.1 arduino-esp32 core notice.
Plai's unverified stock media and M5Gemini/CARDSTICK AI's reused alert samples
and product artwork are replaced with original integration assets.
[Cardputer Mesh Terminal](projects/mesh-terminal/THIRD_PARTY_NOTICES.md) is an exception: its upstream has no
license file and was integrated at the repository owner's explicit decision. It is not represented as licensed;
its notices record that status and the statically linked GPL-3.0-declared Codec2 package.
Build success is not hardware, radio, USB or live-service acceptance; each project's
README lists its external requirements and verification gaps.

## Remaining source candidates

[Native migration status](docs/native-port-status.md) records the complete M5Burner Cardputer ADV audit and exclusion boundaries. Flipper ADV has a genuine source-built prototype, but it is not registered or distributed as a project here until the separate ESP32/ADV contribution permission gap is resolved. Inherited original GPL rights are not treated as missing.

## Native App startup and installation

M5Gemini, CARDSTICK AI, BreezyBox, and SecTrustKey own their upstream Wi-Fi policies (station/AP UI, on-demand shell `wifi`, or radio-off default with on-demand NTP); M5Tuna, Plai, BaitnSwitch, M5MonsterC5 Companion, and USB of Babel use SDK-managed Wi-Fi (`eh_manage_wifi()`). All nine initialize an app-owned SNTP clock on station IP events for cold-boot TLS certificate validation; the SDK starts SNTP automatically only in Launcher mode. Existing clock services are respected, and no extra Wi-Fi manager is added.
lorascout (user-requested Arduino-as-component port) also uses SDK-managed Wi-Fi and the app-owned SNTP clock; it does not call `initArduino()`, whose NVS recovery path could erase shared NVS.
Cardputer Mesh Terminal (user-requested Arduino-as-component port) likewise uses SDK-managed Wi-Fi and the app-owned SNTP clock and does not call `initArduino()`.

Install standalone `app.bin` files through normal EspHub App OTA, which resolves the device's actual partition table. Newly provisioned devices may have 960 KiB Launcher slots/app offset `0x200000`, while existing devices retain older layouts. Building these apps does not migrate that prefix. Never use IDF's generic `app-flash` command, which can target Launcher A rather than the application slot.

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```

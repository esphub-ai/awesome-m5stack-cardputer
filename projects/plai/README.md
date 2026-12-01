# Plai native Cardputer ADV port

Full native [Plai](https://github.com/d4rkmen/plai/tree/9f2a6120d1504f9ed4b319579d4510ca5908b930) Meshtastic communicator, not a demonstration rewrite. Initially supports **m5stack/cardputer-adv only**. Requires an **SX1262 LoRa CAP and microSD**: upstream deliberately shows an error/reboot dialog when these are missing. Keyboard, display, I2S audio, LoRa encryption/routing, node database, direct/channel messaging, settings, statistics, monitor and SD persistence remain upstream implementations.

## EspHub integration

`main.cpp` checks Esc for EspHub Bootloader, starts `eh_agent`, enables SDK-managed WiFi, initializes app-owned SNTP on station IP events for cold-boot TLS, then calls renamed upstream `plai_main`. This pinned revision has no enabled WiFi HAL (`HAL_USE_WIFI` is undefined and WiFi calls are guarded), so no second upstream WiFi stack is started. Original `app_main` is renamed only for that source file. No Arduino component/framework, root build edits, new partitions, NVS namespace prefixes, or SDK changes are used.

Upstream's destructive NVS recovery erase is removed. Settings initialization now tries the original partitions without erasing; it also does not deinitialize shared NVS on destruction. Settings continue using upstream namespaces and keys. No prebuilt upstream NVS image is flashed; defaults are from upstream metadata.

## Pinned sources

- Plai archive commit `9f2a6120d1504f9ed4b319579d4510ca5908b930`; SHA256 `613b9ecc6635e9396c34268cc0ea411512a5fdb1a30431fbe7d86d463f1e53cb`.
- Bundled LovyanGFX, Mooncake and Nanopb runtime are taken from that same immutable archive.
- Meshtastic protobufs are absent from Plai archives because they are a git submodule. Checked-in generated sources in `plai_native/proto/` come from its exact submodule commit `6b1ded439633cd03d4af85b44231b91d1d106278`; archive SHA256 `dcca6b87b2c9d4b3dae5e3157d2475fa67fe3922d69f448a1132e88f49115109`. `plai_native/regenerate_proto.py` reproducibly obtains this pinned source and invokes Nanopb 0.4.9.1; normal builds do not require protoc.
- EspHub SDK **v9.1.0**, ESP-IDF **v5.5.4**.

## Asset rights

GPL licensing of source code does not authorize redistributing third-party stock media. The upstream README credits Icons8 and Epidemic Sound but provides no individual firmware redistribution grants. **None of the 35 icon headers, 19 WAV files or boot PNG originals is included in firmware.** All 55 are replaced before compilation, not merely linker-discarded: no restricted original pixel/sample arrays enter object files or public sccache. `plai_native/replace_assets.py` generates original geometric monograms, a geometric boot mark and distinct synthetic PCM alerts. Per-channel sound selection and native playback/volume controls are retained; bird-named choices now play synthetic alerts. Historical attribution and a file-by-file hash/decision inventory are in `THIRD_PARTY_NOTICES.md`.

No emoji pack, map tiles, screenshots, raw stock audio/art, or upstream firmware binaries are copied into this project or release. Existing SD emoji and map loading remain available for separately obtained lawful user data.

## Build

From repository root, with ESP-IDF v5.5.4 exported:

```sh
export TMPDIR=/home/user/workspace/.cache/tmp
export IDF_TOOLS_PATH=/home/user/workspace/.cache/espressif-tools
export EH_SDK_DIR=/home/user/workspace/.cache/native-sdk/eh_agent
flock /tmp/esphub-native-build.lock python scripts/build.py \
  --project plai --board m5stack/cardputer-adv --version 0.0.0-dev \
  --out /home/user/workspace/generated/native-remaining-builds
```

`EH_SDK_DIR` must resolve to the exact v9.1.0 SDK checkout, not a sibling development HEAD. Omit it to use the repository SDK-tag fetch path. `project.json` intentionally has no ID pending creation of the real private EspHub project.

## Hardware validation still required

A successful build is not a hardware test. Before release verify: Esc bootloader return; ADV keyboard interrupts and Fn combos; display wake/sleep; audio alerts and volume; LoRa CAP discovery, legal regional frequency setup, TX/RX/ACK, crypto, node lists and channels; SD mount and persisted history; optional GPS; SDK provisioning/reconnect and OTA coexistence. Upstream cannot provide a functioning mesh communicator without the required radio and SD accessories.

## License

Plai remains GPL-3.0 (`GPL-3.0.txt`). Keep source, patch, generator, generated protocol files and third-party notices available with binary redistribution; do not relicense this application as MIT merely because the host repository is MIT. Additional dependency notices are in `licenses/`.

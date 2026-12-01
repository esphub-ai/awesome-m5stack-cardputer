# M5Tuna — native Cardputer ADV tuner

This integrates the real [M5Tuna](https://github.com/d4rkmen/M5Tuna/tree/1b7930ea93dcc63a12a40ac6f418fbea87f8c065) ESP-IDF tuner, including Q DSP pitch detection, waveform display, Guitar/Ukulele/Violin/Auto modes, original filters, LED feedback and native HAL. There is no Arduino rewrite or placeholder tuner.

## Supported board

Only `m5stack/cardputer-adv` is declared. Upstream also contains an original-Cardputer fallback, but that path is not verified here and is not advertised as supported.

The unchanged HAL uses native LovyanGFX, TCA8418 keyboard detection, internal I2C GPIO8/9 and the ES8311 codec. ADV microphone pins remain BCK=41, WS=43, DIN=46. PSRAM is explicitly disabled. The display, keyboard mappings, sample buffers and upstream audio/codec setup are not replaced.

At boot the tiny wrapper checks Esc for EspHub Bootloader, starts `eh_agent`, opts into `eh_manage_wifi()`, initializes app-owned SNTP on station IP events, then calls the renamed native upstream entrypoint. SNTP supplies the cold-boot Unix clock needed for SDK TLS; it does not add another Wi-Fi owner. Upstream's only Wi-Fi references are inactive `HAVE_WIFI` conditionals, and its original CMake enables only `HAVE_MIC`; it has no active Wi-Fi owner. This integration preserves that choice. It adds no NVS storage, erasure, credential reset or prefix changes.

## Fixed sources

| Source | Commit | Archive SHA256 |
| --- | --- | --- |
| d4rkmen/M5Tuna | `1b7930ea93dcc63a12a40ac6f418fbea87f8c065` | `08ca6f4da356e9c5c91cb9cfed62b6ef47afcb2d253f028f3eaef9d001766b25` |
| joulupukki/q | `3048b9e489135ec13fd2b3fb3f80b3ae755fbdda` | `89f04f938da84bc91d6a9b4cc03f8d896b4e034ea44d02fd320b6c05a8b92738` |
| joulupukki/q-infra | `ecd71d47f3c47368d4d51cecd2ebae48a4843e0e` | `e0db636167af25e08d53edb8defe9727ab0fbebe0ea9fc3fb339bd6195738237` |

`m5tuna_native/CMakeLists.txt` fetches SHA256-checked archives. The Q forks are those named in upstream `.gitmodules`; the upstream tree omits the actual gitlinks. Q and infra are real header-only sources, not algorithm substitutes. LovyanGFX and the tuna image come from the fixed M5Tuna archive. No upstream source patch is needed: a per-source compile definition renames `app_main`, and a pitch-detector-only compile option disables strict aliasing for Q's float/integer type punning.

## Build

From repository root, with existing IDF v5.5.4 and exact EspHub SDK v9.1.0:

```sh
export TMPDIR=/home/user/workspace/.cache/tmp
export IDF_TOOLS_PATH=/home/user/workspace/.cache/espressif-tools
export EH_SDK_DIR=/home/user/workspace/.cache/native-sdk/eh_agent
. /home/user/workspace/.cache/esp-idf-v5.5.4/export.sh
export PATH="$IDF_TOOLS_PATH/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin:$PATH"
flock /tmp/esphub-native-build.lock python scripts/build.py \
  --project m5tuna --board m5stack/cardputer-adv --version 0.0.0-dev \
  --out /home/user/workspace/generated/native-remaining-builds
```

If `EH_SDK_DIR` is absent, the shared builder fetches the exact tag from `sdk.version` (v9.1.0). Do not substitute an SDK HEAD or v9.1.1. No project ID is invented; the manifest intentionally omits `id` until the parent creates a real private project.

## Verification and gaps

- Two successful local builds: first with the requested build.py CLI, then the same `build_project()` API retaining ELF/config for inspection. Final configuration uses IDF **5.5.4**, SDK **9.1.0**, Xtensa GCC esp-14.2.0_20260121.
- Final `app.bin`: **1,127,920 bytes**; SHA256 `fd95b1f92eb9fe86963ae33bbbc6fe1bf5f405560f3bcf97ecf614b2786c4614`. Fits the shared 4 MiB `app` slot.
- Generated config confirms PSRAM off, CPU 240 MHz, FreeRTOS 1000 Hz and main stack 8192 bytes. Firmware image header and SDK version checks pass in the shared builder.
- IDF's generic check warns the app exceeds the **launcher** slots (1 MiB). That is expected: this is an application for the `app` partition, not a bootloader. Do not use the generated generic `app-flash` command targeting `launcher_a`; use EspHub's normal app install flow.
- No physical-device test was performed. Microphone acquisition, pitch accuracy, latency, silence recovery, heap/stack headroom, codec clocking, keypad, LED, Wi-Fi coexistence, sustained/watchdog behavior and Esc return still require ADV hardware QA. Original-Cardputer support is not claimed. The upstream pitch task overrides the HAL's initial oversampling setting; this is preserved, not silently retuned.

See [third-party notices](THIRD_PARTY_NOTICES.md) and `GPL-3.0.txt`. Distribution must retain notices and provide the complete corresponding build source; a standalone binary is not a complete source-compliant release.

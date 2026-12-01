# Native MicroPython Shell for Cardputer ADV

A native ESP-IDF App embedding the **actual MicroPython v1.27.0 ESP32 engine** and BeanPieChen's original MicroPython Shell v1.2. No Arduino, UiFlow, prebuilt firmware, substitute REPL, BIOS font or stock screenshot.

## Installation

Install/update using normal EspHub App OTA; EspHub SDK/Hub resolve the actual device partition table.

The App image is built for a 4 MiB App slot. Existing devices have different Launcher/App prefixes (including App at 0x200000 or 0x220000); this project never rewrites the partition table, migrates a prefix, or gives a fixed-offset/generic IDF app-flash command. Do not flash build-tree partition/bootloader images.

## Preserved application

The original Shell/editor, native ST7789 framebuffer user module, keyboard, friendly/raw interpreter REPL, dupterm, WLAN menu, SPI SD support, sleep/deep-sleep, colors and brightness are retained. Python modules are frozen into the actual engine, not used in lieu of an engine. The engine's real FreeRTOS MP task and soft-reset loop are retained. Original source notices remain with the fetched sources.

The existing bootloader key check runs before SDK/interpreter/peripheral initialization, followed by one `eh_agent_start()` and the renamed real interpreter entrypoint. WLAN remains application-managed: **no `eh_manage_wifi()`**. When selecting an SSID, the native credential binding reads the SDK's saved networks; an empty password entry uses the saved password for that SSID, while a nonempty entry overrides it. Passwords are not logged or displayed by this bridge. Turning off/disconnecting Wi-Fi is still controlled by the original menu, with no competing SDK reconnect manager.

## Storage safety

The frozen `flashbdev.py` selects the actual runtime `data` partition, requires type data/subtype LittleFS (0x83), a 4096-byte-aligned physical-flash tail, minimum two blocks and no overlap with any runtime app/data partition. No App offset is assumed. The engine's synthetic unallocated-tail registration and NVS erase-on-init-error fallback are removed.

Only LittleFS v2 is mounted. A failed mount is **not** a reason to erase: initialization is allowed only after reading **every byte of the entire data partition** and proving all bytes are 0xff. A nonblank unknown/corrupt volume is preserved with an explicit storage-unavailable diagnostic. The real display Shell/REPL still starts, but internal editor/file writes are unavailable until a compatible filesystem or SD is available. No physical-device layout or filesystem action was performed during implementation.

Existing compatible LittleFS uses the standard 4096-byte ESP32 Partition block device. Compatibility with actual previously installed EspHub volumes still requires hardware validation; host policy tests are not a filesystem interoperability claim.

## Clock compatibility difference

**This EspHub build deliberately uses Unix/1970 as Python's public epoch**, unlike the stock ESP32 MicroPython 2000 epoch. Thus `time.time()`, `time.gmtime(0)`, RTC calendar conversions and VFS timestamps agree with native ESP-IDF system time. Scripts persisting numeric 2000-epoch timestamps need an explicit 946684800-second conversion. Calendar-based RTC calls remain ordinary UTC calendar dates.

The standard `MICROPY_EPOCH_IS_1970=1` path is used throughout MicroPython timeutils. Its actual C implementation is host-tested for epoch/calendar/leap-day and VFS nanosecond conversions. The pinned ntptime package detects 1970/2000 dynamically. The global mbedTLS time callback is patched to return unshifted Unix system time and fill its optional output pointer; **certificate date checks remain enabled**, with the SDK's full CA bundle. The shared native `cardputer_start_clock()` helper owns SNTP, starts/restarts it on got-IP, respects an existing service and handles already-online state; there is no hidden Wi-Fi manager. This project uses the repository's shared `common/app/main/cardputer_clock.h` helper.

## No-PSRAM configuration

Cardputer ADV is built without PSRAM. Bluetooth (unused by this Shell) is disabled; the normal full engine, btree, asyncio/networking bundle, USB, thread support, editor, SD and 64800-byte framebuffer are retained. Automatic split-GC heap remains enabled. Booting and cold TLS plus editor/display/scan concurrency still require real-device memory/largest-block/stack measurements; successful compilation alone does not establish memory headroom.

## Font and licenses

The Toshiba BIOS-extracted font is replaced by explicitly public-domain `dhepper/font8x8` basic ASCII at commit `8e279d2d864e79128e96188a6b9526cfa3fbfef9`. Each source row is doubled vertically and converted from LSB-left to MSB-left. The original module API and 8x16 geometry remain; **glyph appearance changes**, including blank DEL instead of the ROM house glyph. Notices and exact source are in `licenses/`.

Shell and ST7789 are MIT; engine is MIT; LittleFS is BSD-3-Clause; Berkeley DB 1.xx uses its preserved BSD terms; FAT/JPEG use their preserved ChaN notices; PNG is MIT; miniz public-domain/Unlicense. micropython-lib's selected packages retain their individual notices in the pinned source archive. ESP-IDF, mDNS and tinyusb retain their upstream licenses. See `sources.json` and `licenses/`.

## Build and verification

Use the repository's existing builder and SDK pin (v9.1.0), ESP-IDF v5.5.4, board `m5stack/cardputer-adv`, App size 4194304. All engine/Shell/library downloads are fixed Git-SHA archives checked by SHA256; TinyUSB is an exact git SHA, mDNS exact version. `prepare.py` patches only build-tree fetched files. There is no root/common builder extension or extra host protoc/package requirement.

Host checks include actual pinned LittleFS2 C against a bounded RAM flash model (unknown/corrupt mount causes no writes; blank format and editor-style file write/remount/read). This is not proof of interoperability with an actual EspHub volume.


```sh
python3 -m unittest discover -s projects/micropython-shell/tests -p 'test_*.py' -v
python3 projects/micropython-shell/tests/check_epoch.py /path/to/build/_deps/mp_engine-src
python3 projects/micropython-shell/tests/check_littlefs.py /path/to/build/_deps/mp_engine-src
python3 projects/micropython-shell/licenses/verify_font.py
```

Registered EspHub project: `113d94d3-f151-4fcc-a644-f3934ab0395c` (private integration draft). No release/publication/physical flashing is implied by this source directory.

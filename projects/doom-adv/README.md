# Doom ADV

Native ESP-IDF integration of [CardPuterAdvancedDoom](https://github.com/zspuspoki/CardPuterAdvancedDoom/tree/64ca89862472a2cdbdc5d57a8094c19ab4f2f9a5) for **Cardputer ADV only**. The original Cardputer's matrix keyboard is not supported by this project.

## What is included

- Immutable upstream commit and archive checksum, fetched rather than copied/reimplemented.
- Upstream PrBoom/GBADoom engine, ADV TCA8418 keyboard, ES8311 sound and display.
- EspHub agent/Wi-Fi startup and the common physical return-to-Bootloader key.
- A read-only, flash-mapped **user-supplied converted IWAD**, kept outside `app.bin`.
- A setup screen when the data partition is missing, incomplete or corrupt. No empty/fake game is presented as playable.

**No WAD/game data is bundled. A normal firmware-only installation initially shows the setup screen.** Game data must be prepared and installed separately as described below. This project is initially a private EspHub draft; compilation/host tests are not a claim of hardware gameplay verification.

## Source changes

The full adaptation is in `doom_adv/esphub.patch`:

1. Rename upstream `app_main` to `doom_adv_main` at compile time; the integration owns the SDK entrypoint.
2. Replace upstream's built-in IWAD initialization with the integration's validated mmap loader. Exclude both its IWAD C array and `doom_iwad.c` from the build.
3. Yield one RTOS tick after each displayed frame so the idle and EspHub networking tasks can run; do not globally disable watchdogs.
4. Replace the 256 KiB reciprocal constant table with bit-exact integer arithmetic in `doom_reciprocal.h`. Every table entry for inputs 0..65536 has been compared against the pinned source; host tests exhaust this input domain. This saves flash for the SDK without changing the fixed-point results. Runtime frame rate still needs hardware validation.

There is no Arduino framework. LovyanGFX's upstream ESP-IDF source list includes an `arduino_default` platform directory with platform guards; that does not introduce an Arduino component.

## Build and tests

Use ESP-IDF **v5.5.4**, matching this repository's CI. The SDK version is read from `sdk.version`.

```sh
npm run validate
npm test
python3 scripts/build.py --project doom-adv --board m5stack/cardputer-adv --out dist
```

Builds emit the application and release metadata under `dist/doom-adv/m5stack_cardputer-adv/`. CI does not build, publish or upload a game-data image.

The loader validates the 64-byte `EHDOOM01` envelope, size/version, IWAD directory/lump bounds and SHA-256 before mapping game data. The legacy engine still trusts its data structures: this is **not** a sandbox for untrusted WADs.

## Prepare your own game data

You need a **legally usable IWAD already converted to the pinned GBADoom engine's format**, either a binary converted IWAD or its GbaWadUtil C-array output. Stock Doom/Freedoom IWADs do **not** work directly. The current/latest converter is not automatically compatible with this older engine's map structures; follow the pinned upstream's conversion instructions and verify the result. `prepare_wad.py` is an envelope/layout utility, **not a WAD converter**.

Do not distribute modified shareware/commercial data merely because the engine is GPL. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Run from the repository root, with inputs/outputs outside the repository:

```sh
python3 projects/doom-adv/prepare_wad.py \
  --converted \
  --input /path/to/your-converted.wad \
  --output /tmp/doom-wad.bin \
  --app-bin dist/doom-adv/m5stack_cardputer-adv/app.bin \
  --layout-output /tmp/doom-layout.json
```

A converter-generated `doom1.c` can be used as `--input` instead, provided you are authorized to use its data. The tool never downloads assets. `--converted` acknowledges the format requirement; it is not proof that arbitrary data is compatible. A SHA-256/structural check is not a gameplay test.

The layout planner rounds the actual application up to 64 KiB, the enveloped WAD up to 4 KiB, preserves the **0x220000-byte immutable EspHub prefix**, and rejects an app/data combination exceeding the ADV's **8 MiB** flash. It proposes exactly two mutable-tail partitions:

- `app`, type `app`, subtype `ota_2`;
- `doom_wad`, type `data`, subtype `0x40`.

For example, an app fitting `0x150000` bytes and a 4,778,556-byte converted WAD plus its 64-byte envelope fit as follows (this is a size example, not permission to redistribute that WAD):

| Partition | Offset | Size |
| --- | --- | --- |
| Immutable EspHub prefix | `0x0` | `0x220000` |
| `app` | `0x220000` | `0x150000` |
| `doom_wad` | `0x370000` | `0x48f000` |
| Unused | `0x7ff000` | `0x1000` |

Always generate a fresh proposal for your exact firmware and data. Large IWADs will not fit. There is no LittleFS partition in this example layout.

## Install the separate data partition

This is an explicit user-authorized setup operation, **not** performed by the firmware, build, tests or CI:

1. Back up any existing device files. Enter **EspHub Bootloader** and verify the device is online in that role.
2. Inspect `/tmp/doom-layout.json`. Use EspHub `ota_set_layout` with its `partitions` array. **Changing the layout erases mutable-tail data, including existing LittleFS files. Set `erase_data=true` only after explicit permission to erase them.** The immutable launcher/NVS prefix must stay intact.
3. Wait for the layout command's verified receipt/new Bootloader session. Do not blindly repeat an operation with unknown outcome.
4. Upload the private `/tmp/doom-wad.bin` using `ota_prepare_upload` with `kind="partition"` and its exact byte size. Call `ota_install` with `kind="partition"`, `label="doom_wad"`, the uploaded URL, byte size and returned SHA-256. This writes the data partition without starting the game. Verify its receipt.
5. Install this project's `app.bin` using `ota_install` with `kind="app"`, or use the matching EspHub project release after one is published. Do not flash upstream's merged image at `0x0`; it replaces the EspHub layout/bootloaders.
6. Verify the new application boot and serial log (`Mapped user-provided IWAD` / `Launch DOOM`), then test keyboard, audio and gameplay. If setup is shown, check the partition label, envelope/checksum and conversion format.

The default repository table contains `data` (LittleFS), **not** `doom_wad`; putting an envelope into LittleFS or merely renaming an undersized partition is not sufficient. `ota_resize_app` alone cannot create the custom partition. Do not use the example offsets above as universal raw-flash offsets after choosing a different layout.

## Controls and return to Bootloader

Upstream controls include `;` forward, `.` backward, `l` left, `'` right, `Opt` fire, `Ctrl`/`Alt` strafe, `Fn` use, `Tab` map, and `1`–`7` weapons.

To return to EspHub Bootloader, **hold the top-left Esc / backtick key while powering on or pressing RST**. The common ADV boot-key check runs before the SDK, keyboard and game initialize. This remains available even if the game cannot start or networking is unavailable. Wireless Bootloader entry uses the SDK; it still needs hardware verification under gameplay load.

## Verification boundary

Host tests cover the native envelope validator, layout capacity/alignment, preparation CLI and the reciprocal arithmetic. They do not emulate the keyboard, ES8311, renderer, networking or game rules. Cardputer ADV has no PSRAM: the legacy engine's up-to-256-KiB zone plus display/audio and SDK Wi-Fi/TLS need a real memory/performance check. Upstream documents save/load crashes without SD and occasional game crashes; these are not claimed fixed. Do not use save/load without independently validating SD mounting and persistence. No physical device was flashed by this integration task.

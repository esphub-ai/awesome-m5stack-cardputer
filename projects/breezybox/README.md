# BreezyBox (Cardputer & Cardputer ADV)

Native ESP-IDF integration of [chrisdiana/breezybox-cardputer](https://github.com/chrisdiana/breezybox-cardputer) (`0a168b28b255a90d852b823957af42303a8cda29`) for `m5stack/cardputer` and `m5stack/cardputer-adv`.

## What is preserved
- Full upstream BusyBox-inspired shell, virtual terminals (F1–F4), vi editor, Lua runtime, SSH client, BLE keyboard support, ELF loader, and built-in commands (`wget`, `gzip`, `plasma`, `celeste`, etc.).
- Automatically mounts EspHub's existing `data` LittleFS partition without modifying the device partition table.
- Minimal patch preserves EspHub's shared NVS and default event loop in `cmd/wifi.c`.
- EspHub SDK v9.1.0 (`eh_agent_start`, `cardputer_start_clock`) and startup `Esc` bootloader recovery.

## Requirements & verification boundaries
- Build and image metadata are verified locally on ESP-IDF 5.5.4; on-device terminal, BLE keyboard, SSH and Wi-Fi coexistence testing are not yet performed.

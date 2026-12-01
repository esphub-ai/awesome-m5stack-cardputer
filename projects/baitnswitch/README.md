# BaitnSwitch (Cardputer ADV)

Native ESP-IDF integration of [integerQuant/baitnswitch](https://github.com/integerQuant/baitnswitch) (`6908419ef2dce71cb43e6c2d52a0c3afc47c9493`) for `m5stack/cardputer-adv`.

## What is preserved
- Full upstream C application: SD payload browser, streamed SHA-256 inspection, preflight checks, USB Host RCM target detection and injection flow, LCD UI, keyboard and diagnostics.
- EspHub SDK v9.1.0 (`eh_agent_start`, `eh_manage_wifi`, `cardputer_start_clock`) and startup `Esc` bootloader recovery (`cardputer_check_bootloader_button`).
- Standard EspHub App OTA without changing the device partition table.

## Requirements & verification boundaries
- No payloads are bundled; supply payloads on a FAT32 microSD card.
- USB Host uses the USB-C OTG peripheral (`CONFIG_ESP_CONSOLE_NONE=y`).
- Local ESP-IDF 5.5.4 build and image verification passed; on-device USB Host and SD card hardware behavior are not yet verified.

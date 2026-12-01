# USB of Babel (Cardputer ADV)

Native ESP-IDF integration of [BenjaminAddison/babel-USB-Cardputer](https://github.com/BenjaminAddison/babel-USB-Cardputer) (`2d4e51e16c5edb219af053be1c7a72b09f7e50cd`) for `m5stack/cardputer-adv`.

## What is preserved
- Full upstream virtual MTP drive, Library-of-Babel path lookup, 3D air-shaft renderer, TCA8418 keyboard and BMI270 IMU handling.
- Pinned upstream TinyUSB MTP submodule (`RigoLigoRLC/espressif-tinyusb-component@db3c264587fe807d43fbd6b8270ca98936e507c7`).
- Minimal patch removes automatic `nvs_flash_erase()` fallback so shared EspHub NVS credentials and device identity are preserved.
- EspHub SDK v9.1.0 (`eh_agent_start`, `eh_manage_wifi`, `cardputer_start_clock`) and startup `Esc` bootloader recovery.

## Requirements & verification boundaries
- TinyUSB device mode owns the USB-C OTG peripheral (`CONFIG_ESP_CONSOLE_NONE=y`).
- Local ESP-IDF 5.5.4 build and image verification passed; on-device USB MTP host enumeration and IMU/display behavior are not yet verified.

# M5MonsterC5 Companion (Cardputer & Cardputer ADV)

Native ESP-IDF integration of [C5Lab/M5MonsterC5-CardputerADV](https://github.com/C5Lab/M5MonsterC5-CardputerADV) (`e2a1f370689bdac30e5973edfd668cb8c9c205ca`) for `m5stack/cardputer` (`BOARD_K132`) and `m5stack/cardputer-adv` (`BOARD_ADV`).

## What is preserved
- Complete upstream companion UI, UART protocol handler, parsers, display/keyboard/buzzer drivers and settings.
- Minimal patch removes automatic `nvs_flash_erase()` fallback so shared EspHub NVS credentials and device identity are preserved.
- EspHub SDK v9.1.0 (`eh_agent_start`, `eh_manage_wifi`, `cardputer_start_clock`) and startup `Esc` bootloader recovery.

## Requirements & verification boundaries
- Requires an external M5MonsterC5 (ESP32-C5) add-on board running JanOS over UART for companion functionality.
- Build and image metadata are verified locally on ESP-IDF 5.5.4; physical hardware and UART companion testing are not yet performed.

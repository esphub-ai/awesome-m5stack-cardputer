# CARDSTICK AI (Cardputer & Cardputer ADV)

Native ESP-IDF integration of [AndryTheBeast/CARDSTICK-AI](https://github.com/AndryTheBeast/CARDSTICK-AI) (`5cd545dc15c6cf22d68dc35ed034e00f4c0b59d0`, GPL-3.0) for `m5stack/cardputer` and `m5stack/cardputer-adv`.

## What is preserved
- Full upstream Gemini Live voice and keyboard text assistant, SD chat history, web configuration portal and automatic Cardputer / Cardputer ADV hardware detection (`HalCardputer`).
- Minimal patch preserves EspHub's shared default event loop and NVS, attaches the ESP-IDF certificate bundle for TLS WebSockets, and replaces unverified audio/logo assets with original integration assets.
- EspHub SDK v9.1.0 (`eh_agent_start`, `cardputer_start_clock`) and startup `Esc` bootloader recovery.

## Requirements & verification boundaries
- Requires a user-supplied Google Gemini API key and supported Gemini Live model.
- Build and image metadata are verified locally on ESP-IDF 5.5.4; live voice/API/SD hardware testing is not yet performed.

# SecTrustKey (Cardputer ADV)

Native ESP-IDF integration of [TakMashhido/SecTrustKey](https://github.com/TakMashhido/SecTrustKey) (`97cb168cf991385a382a15023d2cdce62dd82a49`, AGPL-3.0) for `m5stack/cardputer-adv`.

## What is preserved
- Full upstream FIDO2 passkey, OpenPGP card, PIV and TOTP/OATH security key stack with EdDSA/Ed25519 support, on-screen confirmation UI, encrypted SD backup and on-demand NTP clock sync.
- Minimal patch adds EspHub `data` partition fallback when `fido_store`/`stk_store` is absent, enables TLS 1.2 client support in the custom mbedTLS build for EspHub SDK compatibility, and preserves EspHub's startup `Esc` bootloader recovery.

## Requirements & verification boundaries
- When running on the standard EspHub partition table, credentials are stored in the `data` partition (re-flashing another app that formats `data` will erase stored keys; use SecTrustKey's encrypted SD card backup).
- Wi-Fi remains off by default to preserve SecTrustKey's security model; hold `Esc` at boot to return to EspHub Bootloader for wireless OTA.
- Build and image metadata are verified locally on ESP-IDF 5.5.4; physical USB HID/CCID, key storage and on-screen confirmation testing are not yet performed.

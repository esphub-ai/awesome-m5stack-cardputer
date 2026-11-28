# awesome-m5stack-cardputer

EspHub projects and firmware examples for the **M5Stack Cardputer** series (`m5stack/cardputer`, `m5stack/cardputer-adv`).

## Supported Boards

| Board ID | Model | SoC | Flash | `m5_board_id` |
|---|---|---|---|---|
| `m5stack/cardputer` | M5Stack Cardputer | `esp32s3` | 8 MB (Quad) | `14` |
| `m5stack/cardputer-adv` | M5Stack Cardputer-Adv | `esp32s3` | 8 MB (Quad) | `24` |

## Projects

| Slug | Name | Boards | EspHub Project ID |
|---|---|---|---|
| `buttons` | Cardputer-Adv Buttons | `m5stack/cardputer-adv` | `33124770-1504-4d05-8dca-3e2981c8d491` |
| `cardputer-buttons` | Cardputer Buttons | `m5stack/cardputer` | `0e3427e0-6480-48e9-b09e-7c62f31f8021` |
| `clock` | Cardputer-Adv Clock | `m5stack/cardputer-adv` | `51ccefc5-374c-4cf9-84fa-a835bd2d6242` |
| `display-shapes` | Cardputer Display Shapes | `m5stack/cardputer`, `m5stack/cardputer-adv` | `3a251f45-4b63-4610-84c3-8a26fca6e809` |
| `factory-demo` | Cardputer-Adv Factory Demo | `m5stack/cardputer-adv` | `2ee57a62-f7c0-4a27-88ef-1b516c2c3a4e` |
| `imu` | Cardputer-Adv IMU | `m5stack/cardputer-adv` | `bd678ceb-6a97-4820-923e-07291b1950dc` |
| `ir-nec` | Cardputer-Adv IR NEC | `m5stack/cardputer-adv` | `aee7b384-004a-4289-b72f-a1f0aff88114` |
| `keyboard-ble` | Cardputer-Adv BLE Keyboard | `m5stack/cardputer-adv` | `bd2d85da-bc9f-4b98-93f3-0b0177df55c6` |
| `keyboard-multi` | Cardputer-Adv Keyboard Multi | `m5stack/cardputer-adv` | `17516bb1-a3b7-4078-95a1-5752977bfa02` |
| `keyboard-single` | Cardputer-Adv Keyboard Single | `m5stack/cardputer-adv` | `e2811e3b-1c17-43ce-935d-df58c4061eed` |
| `keyboard-text` | Cardputer-Adv Keyboard Text | `m5stack/cardputer-adv` | `81602559-55fb-438b-9e39-c941c2a4f39a` |
| `keyboard-usb` | Cardputer-Adv USB Keyboard | `m5stack/cardputer-adv` | `91830ec7-cf82-4084-bff1-f73c000f67e6` |
| `microphone` | Cardputer-Adv Microphone | `m5stack/cardputer-adv` | `9d3c20ac-e9e8-49a5-83b3-cf498d4f28cc` |
| `record-wav` | Cardputer-Adv Record WAV | `m5stack/cardputer-adv` | `cf5d581b-ee6b-4b78-ba97-fd2b3010ab7d` |
| `sd-card` | Cardputer-Adv SD Card | `m5stack/cardputer-adv` | `a1735245-0424-4fc9-b682-e5249674a16a` |
| `speaker-tones` | Cardputer-Adv Speaker Tones | `m5stack/cardputer-adv` | `b600bddd-5a0b-4b0e-9d5f-5516d9de8a51` |
| `wifi-scan` | Cardputer-Adv Wi-Fi Scan | `m5stack/cardputer-adv` | `3014d108-74dc-4506-8111-534ba73998ef` |

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```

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
| `factory-demo` | Cardputer-Adv Factory Demo | `m5stack/cardputer-adv` | `2ee57a62-f7c0-4a27-88ef-1b516c2c3a4e` |

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```

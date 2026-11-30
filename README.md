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
| `ruview-csi` | RuView Wi-Fi CSI Node | `m5stack/cardputer`, `m5stack/cardputer-adv` | `cb4b9518-4499-47bb-b5c4-ca9911f432a1` |
| `sky-rf-deck` | Cardputer-Adv Sky & RF Deck | `m5stack/cardputer-adv` | `ec3a0276-81d6-4742-95f2-d55685e0061f` |
| `tape-loader` | Cardputer 8-Bit Tape Loader | `m5stack/cardputer`, `m5stack/cardputer-adv` | `dbb0e03f-d6fe-4e06-86dc-a77bb761c3cf` |
| `userdemo-plus` | Cardputer-Adv UserDemo Plus | `m5stack/cardputer-adv` | `72e30690-66ae-48e8-be21-1cd6d1cfded5` |
| `xiaozhi` | Xiaozhi AI Assistant | `m5stack/cardputer-adv` | `2a0abb21-5fa4-496b-be3d-f05c246d832e` |
| `xiaozhi-adv-car` | Xiaozhi Adv Car | `m5stack/cardputer-adv` | `27446f32-982e-467b-92e6-83ee89507e3d` |
| `xiaozhi-cardputer` | Xiaozhi Cardputer | `m5stack/cardputer` | `ee854148-8baf-4ca4-acda-a7520f546d84` |

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```

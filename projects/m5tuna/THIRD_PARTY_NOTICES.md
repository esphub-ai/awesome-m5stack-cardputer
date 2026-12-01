# M5Tuna source and third-party notices

## M5Tuna

Source: https://github.com/d4rkmen/M5Tuna/tree/1b7930ea93dcc63a12a40ac6f418fbea87f8c065

M5Tuna's README declares GPL; the pitch detector, defines and median-filter source explicitly declare **GPL-3.0-or-later**, copyright (c) 2024 Boyd Timothy. Other retained application/HAL headers credit d4rkmen (2025) and Forairaaaaa (2023). The wrapper is GPL-3.0-or-later. See `GPL-3.0.txt` for the license text. No upstream copyright/license headers are removed or rewritten.

The native source is compiled unchanged. Integration adds a renamed entrypoint compile definition, the original HAVE_MIC and BUILD_NUMBER definitions, pinned source/include discovery and a pitch-detector-only `-fno-strict-aliasing` flag for Q's reference-based float/integer type punning. It does not replace Q DSP or port the app to Arduino.

The original `main/app/assets/tuna.h` image is retained unmodified from this same GPL-declared repository. It contains lcd-image-converter provenance but no separate asset-specific license; no broader asset rights are claimed. The original instrument tunings, UI, filters and audio capture path are retained.

## Q DSP and infra

- Q fork named in upstream `.gitmodules`: https://github.com/joulupukki/q/tree/3048b9e489135ec13fd2b3fb3f80b3ae755fbdda
- infra fork named in upstream `.gitmodules`: https://github.com/joulupukki/q-infra/tree/ecd71d47f3c47368d4d51cecd2ebae48a4843e0e
- Q: copyright (c) 2014–2023 Joel de Guzman, MIT; `licenses/Q-MIT.txt`.
- infra used headers: copyright (c) 2016–2023 Joel de Guzman, MIT; `licenses/infra-MIT.txt` transcribes the MIT grant referenced in the source headers. The fetched source retains its original notices.

M5Tuna's commit contains `.gitmodules` but **no extra_components gitlinks or directory**, so there is no recoverable upstream-selected Q revision. The explicit, independently pinned forks above supply the actual header-only pitch/conditioning/support algorithms used by M5Tuna. No desktop Q I/O, examples, test assets or infra filesystem implementation is linked into this firmware.

## Other bundled upstream code

- LovyanGFX is vendored inside the fixed M5Tuna archive (not fetched at floating HEAD). FreeBSD/BSD/MIT-derived code and Adafruit/Bodmer/lovyan03 notices: `licenses/LovyanGFX.txt`.
- LovyanGFX font notices: `licenses/efont-COPYRIGHT.txt`, `licenses/GFXFF.txt`, `licenses/IPA-Font.txt`. The upstream archive retains the complete original files and notices.
- One Euro Filter: Nicolas Roussel, Géry Casiez, copyright 2019 Inria, BSD-3-Clause; full upstream notice in `licenses/OneEuroFilter-BSD-3-Clause.txt`.
- Upstream I2C/battery HAL files identify Apache-2.0; license text in `licenses/Apache-2.0.txt`. All original individual attribution headers remain in the fetched source.
- ESP-IDF and EspHub SDK retain their own source and third-party licenses. Exact SDK v9.1.0 is selected by the repository builder; it is not supplied by this project's Q archives.

## Binary distribution and corresponding source

Distribute these notices and the GPL license with the firmware. Provide the complete corresponding source for the exact distributed build: this project directory (wrapper and build configuration), the three pinned archives, the repository's shared builder/bootloader configuration, EspHub SDK v9.1.0 and required ESP-IDF v5.5.4 source/build tooling with their own notices. Do not represent `app.bin` alone as a complete GPL/source distribution. The repository's real release process must preserve source access for recipients; this integration does not publish a release or create a private EspHub project.

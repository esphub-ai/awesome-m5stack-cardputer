# Third-party notices

## M5Gemini

Source: https://github.com/d4rkmen/M5Gemini/tree/d66dc1e7e199a1b75aa49ab2b05fe1477534f908

Upstream README, License section, verbatim:

> This project is licensed under the GNU General Public License

The pinned tree contains no top-level LICENSE/COPYING and no version-specific GPL declaration in its application headers. The exact grant is therefore **GNU GPL, version unspecified**, not GPL-2.0-only or GPL-3.0-only. GPL is an affirmative license grant; an unspecified version is not treated as absence of permission. GPL §9 (v2) / §14 (v3) address programs without a specified version. Copies of both versions are included for reference; original upstream copyright and component notices remain in fetched source. Before distributing binaries, fulfill the chosen applicable GPL version's corresponding-source and notice obligations, including this integration's patch and build instructions. This integration does not relicense upstream code.

Upstream application headers credit Forairaaaaa and retain other existing attribution. This project fetches the exact source archive, verifies SHA256, and applies the supplied human-readable `m5gemini_native/esphub.patch`. No upstream notices are removed.

## Embedded libraries and artwork

- LovyanGFX: preserve `components/LovyanGFX/license.txt` (MIT/BSD and incorporated notices), individual headers, font and utility notices. Copy provided as `LovyanGFX-NOTICES.txt`.
- mjson: Cesanta Software Limited, MIT license in `components/mjson/src/mjson.h`; copy provided as `mjson-LICENSE.txt`.
- HAL I2C and battery source headers explicitly declare Apache License 2.0. Other source attribution is retained as-is.
- Fonts preserve upstream font notices, including efont and Geist references, in the fetched source. No independent font relicensing claim is made here.
- Upstream application `main/app/assets` contains UI icon/animation/QR/font C data. Non-branded UI animations and fonts retain their existing notices. No blanket GPL claim is made for third-party product artwork.
- **Excluded audio:** upstream `main/sound/error.wav` SHA256 `0ff8977406591217c156f5cfda1b367e6d356a5b333fb3636ba01f9d980f644e` is byte-identical to an Epidemic Sound-credited sample in Plai (parent cross-project audit). Neither this WAV nor upstream `snap.wav` is embedded. They are replaced with original synthesized tones in `m5gemini_native/sound`, created from mathematical sine waves only. Generator `make_assets.py`, generated WAVs and geometric icon are MIT-licensed integration-owned work; no sampled audio input.
- **Excluded brand artwork:** upstream `gemini_icon.h` is recognizable product artwork; the upstream `qr_gemini.h` also includes a center logo. Both includes are removed by the patch. The former is replaced with an original monochrome geometric speech icon; the latter with plain-text API-key instructions linking the same official service. Unused `qr_deepgram.h` and `qr_elevenlabs.h` are never compiled. Gemini/Google remain nominative product/service names, not a claim of affiliation or a license to their marks. API speech implementation is unchanged.
- `upstream-assets.json` records original hashes, exclusion dispositions and generated replacement hashes. The build's embed rules reference local replacement WAVs directly, so exclusions apply before object generation, not as a post-build binary edit.

## ROM/game-data audit

M5Gemini is a Gemini Live speech assistant, not a Spectrum emulator. The pinned tree has no Spectrum firmware ROM, commercial game ROM, Z80/SNA snapshot, or TAP/TZX game payload. No emulator/game data is downloaded, embedded, or redistributed by this integration. Consequently a separately supplied user-owned ROM loader is neither needed nor added. Upstream example directories are not compiled into the application. Only the native application (with the documented asset exclusions), native HAL, vendored LovyanGFX and mjson are compiled.

## Integration-owned files

The small `main.cpp` wrapper is MIT-licensed as marked. Upstream modifications remain subject to the upstream license. EspHub SDK and ESP-IDF retain their own licenses; the SDK tag is fixed by repository `sdk.version` (v9.1.0 at integration time).

# Plai third-party notices and embedded asset audit

## Code

Plai by d4rkmen and contributors is GPL-3.0, preserved in `GPL-3.0.txt`.
This native port and its original generated assets are GPL-3.0-or-later.
Upstream source: commit `9f2a6120d1504f9ed4b319579d4510ca5908b930`.
No claim is made that GPL on code grants rights to separately sourced media.

- Meshtastic protobufs: GPL-3.0, exact upstream submodule commit `6b1ded439633cd03d4af85b44231b91d1d106278`; license in `plai_native/proto/LICENSE`.
- Mooncake / smooth_menu: MIT, Forairaaaaa; notices in `licenses/`.
- LovyanGFX: FreeBSD/MIT/BSD notices retained in `licenses/LovyanGFX.txt`; full source headers and font notices remain in fetched sources. No Arduino framework is linked.
- Embedded efont Unicode fonts: Electronic Font Open Laboratory, 3-clause BSD; `licenses/efont.txt`. Geist subset: Geist Project Authors, SIL OFL 1.1, `licenses/Geist-OFL.txt` (copyright retained in original font source). Tom-Thumb / Raccoon Fixed4x6: Brian Swetland / Robey Pointer, CC0 option with attribution in `licenses/Tom-Thumb.md`. Other LovyanGFX font notices: `licenses/GFXFF.txt` and `licenses/IPA.txt`.
- Nanopb: zlib license, Petteri Aimonen; `licenses/nanopb.txt`.
- EspHub SDK v9.1.0: MIT; `licenses/esphub-sdk.txt`.
- Original upstream credit retained: icons by [Icons8](https://icons8.com), sounds from [Epidemic Sound](https://www.epidemicsound.com/). Those source assets are **not included** in firmware. These credits are historical provenance, not endorsement or authorization.
- Upstream Google Noto Color Emoji (SIL OFL 1.1) and example map/picture assets are not embedded, copied into this project, or packaged for release. External user-provided SD emoji/maps remain supported; users must obtain lawful resources separately.

## Build-time exclusion policy

Each media file below has been reviewed at the pinned revision. No individual source URL, author, license grant, or firmware redistribution permission is provided; status for each is **unverified: do not distribute original**. Conservatively replace even assets that may have been originally hand-drawn. The archive is fetched for source compilation, but before any source is registered/compiled, `replace_assets.py` overwrites every icon header, every WAV and the boot PNG. No stock byte array is compiled, not even into a linker-discarded or public sccache object. Only original monogram pixel data and original short synthesized PCM alerts enter `.o` files. Alert filenames/selection indices remain unchanged so native per-channel audio controls work; bird names now select distinct synthetic tones rather than bird recordings.

The following SHA256 values identify excluded originals for audit only; originals are not checked in.

| Upstream path | Original SHA256 | Provenance evidence | Decision |
|---|---|---|---|
| `main/apps/app_channels/assets/app_channels.h` | `ccde675ab64dace4d20d5c515b5ad272c007f233e19ad5c419a49c3879856411` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_channels/assets/channels_big.h` | `fbd10b6dd54aa7911f5bc63cbde939059b5d9506d5334b61914b3ddab8dfeb48` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_channels/assets/edit.h` | `17de915a1ecb4fb6f2d98ec5e14c019958db9b317671344aeaf8ae7550dc1d9b` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_channels/assets/sound_off.h` | `7c36a6a497f74cf6ddc6d02d98a8b468b45e763f09e5c41f974607fff21726dc` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_graphs/assets/app_graphs.h` | `564d802a5ef0d686142312558c28192e6dc412d9bc4d2e46589485ec2403cbfb` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_graphs/assets/graphs_big.h` | `53108812d84c432e0c6a6e52ebda8ce324887860cd66f4c04d3a64b9bc54c657` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_monitor/assets/app_monitor.h` | `4f12786e2025998066436759ef24d4835d126cfe99aef9f935a7fb146a9cd80e` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_monitor/assets/monitor_big.h` | `33541437c71d1339f69e597fa747adf95995d9a60945da1da2eb55bb837e8a04` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/app_nodes.h` | `f4a81b878107304ef071f84720ba2eb2e038c684c6c7a92dee46c84dfcd66809` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/chat.h` | `32aa4ab52914dd782f1b9ae41fb4bca17ab5d1d015ddaf1cb85330ddbd35f737` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/chat_old.h` | `b12fd1347a7e48eedf888eb644d04f7a93c25582bb0e51f99feebc8b8c5ef944` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/key_mismatch.h` | `072fa87e88e0a8ad38064c8b1fa11e9ab14a9e805bc02fbbaf8e56f61b47b280` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/key_pke.h` | `2d08b49081575376428226be543019d2f0762eb59c3bec4c7940cfcac2ecc2fd` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/key_shared.h` | `236b0e32cda60ae5c511a133f43f901784b3d638d26ff8bdf000a86f19f94343` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/nodes_big.h` | `c775b3779b7f3f6b9dec72278224c734674ab87a4ede808c39ad8ae6f5407eab` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/pos_external.h` | `a27fea3711fe97851c261d010e4a6f51eb434b62af8ca38c7ebff614c656c323` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/pos_internal.h` | `5fed3f7ae3050cf4f5e9ed133b62df0e30931c5c9b9c8046698f362b37fca6a5` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/pos_manual.h` | `3d2cca21e6a1ed39b43d066383e4f42bdb97045c9e4cfe6d17ff4c1c09f621ec` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/pwr.h` | `0f1024da49d700dba3ac88db93aa1167d1441336b1d6f6e409d7c7cd30c62660` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/pwr1.h` | `c994b7944a2a4f2a22aa6ab36ea0d3fb8a4adfed182bbd1cefd3c64d54ed152a` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/trace_err.h` | `a7c83d12735b874f9019c1e7b542bccb91ef4f45d6c8a892a0db4c43f1150575` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/trace_ok.h` | `2c8079095df52d35b60b91e148d2861094bf91e91be83a38ea04ba9800b25178` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_nodes/assets/trace_pending.h` | `07ea70cdc020080ec306ba1d76fcbea916bcb6df4b621c045b8e9c953f1c63e5` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_settings/assets/app_settings.h` | `96012ddbde98d735370f7e9c88ff8ef409084aababdebe9d3eaba643fe7843ec` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_settings/assets/setting_big.h` | `2f493b8498374319bd76762c67d21f8b64242d9ca80bb57b82bdd56e8f480523` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_stats/assets/app_stats.h` | `e33975d851b8196f52db563a345fdf55f0b2170afeba60e70c399fc94db1e4ce` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_stats/assets/stat_db.h` | `87cf67d5238290dd26ed285a97080d74b697f0f60d31c8975eda3ed72f5c06d7` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_stats/assets/stat_gps.h` | `16f9c1b1da6647476dd0e51772bd23592b00480821afc7a20e8c759ead9d5ba4` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_stats/assets/stat_mesh.h` | `e9e52a4b1354f23f8d6a1aac21a3deab372c41afd799c8e3e91c862657358773` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_stats/assets/stat_node.h` | `5778ae203ad8eb604d80c169f041672cdfe7d70a4ff3cab02f9c5936e243ffe1` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_stats/assets/stat_radio.h` | `ead0828fd3a33760f30a6d0b1e0dbfa7b1d947fdb40d9d9c7dc226c3df732954` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_stats/assets/stat_system.h` | `55cf54f766b8957494f2bedcae092d75fc57c1f7281adc9d1f0816209b7775dd` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_stats/assets/stat_tasks.h` | `5dea7c8a693441318f818adf4a33d59be888527d7e647810e020a2eff0684e08` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/app_stats/assets/stats_big.h` | `ae4be2d4dc32b36fd08412e9b15149635f36869d8f4ca5026886ad0320d4edfa` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/apps/launcher/views/system_bar/assets/bat.h` | `10b564c6955b59be7d78a0211a3098db17ca199b9c6f329b003464cc51e2e5b2` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/image/boot_logo.png` | `d94d62b270481139796a96036671cfd625cfdd946182a34222f18f065f6fa5b7` | Icons8 (general upstream attribution only); exact creator not identified | Replaced before compilation |
| `main/sound/boot_sound.wav` | `6102dbfe619d78d87cf72343a54376eaba1b45cedb73bc664c2e48254d84c6c1` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/cb_press.wav` | `4bf1ca66d35ad5c4619138658c849de6b1944d9117b4e11eda48ada972da0c42` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/cb_release.wav` | `e5a09be4daaafa8637c47e5fa614ed9b107944c54d56e08c4abe189e0ef93636` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/chicken.wav` | `13cae62c2f95f743df87d3ce0b16f818a8fb4f8385749a32044ef6caec4157fc` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/duck.wav` | `5906b9f67a4a46a5f9f72803e703fe99f9c803ebdcc8fe6b602178dc82fc50af` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/eagle.wav` | `ab918a0cfc9c6cb6a272c5074b7cf43b6f098dcab5bc534b5fceea94499c7ce1` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/eight_bit.wav` | `5ee2c902c96798875e28f2152ee623624552c44f62c26ac4f553cd31d0ffbcb0` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/error.wav` | `0ff8977406591217c156f5cfda1b367e6d356a5b333fb3636ba01f9d980f644e` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/gps.wav` | `99ce7d3c892ec0c997fef5a5e6fd2087a0e291f5053d4e573e2e876587318411` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/knock.wav` | `27517b2fdeefa1817ff2a0aecbcbda86c0c9646d2260ad7011599fb4c9bc5275` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/morse.wav` | `c7fb00828ebfc2eb4bc334b3d20ebdf41b8bfdd105ed85fac80bc586268991ae` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/parrot.wav` | `294b0d894b2f99a7e901439532c7138bb70381174769e2da196ac59c87bd390f` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/pum_pam.wav` | `74dc5993fe8dfe73f3aa70553c0b45247cf08f76b628709ed83b83aa42254ff0` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/seagull.wav` | `9e43456ec58f4782b314ae19343b831a7c9218016ba21c99c77f84c0c5b46eae` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/trace.wav` | `c623f658c1f7fb47aab288b42d847b50f4f199e70f35f29c2dd30f539ada06dd` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/tum_tum.wav` | `2a9fe61d5dd53cd1034bdcaec9c74dba4bcf7b6c0b81d656e07035e91ad8fc24` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/usb_connected.wav` | `fbc175204e83a2ad5c0cf9de4756c242da96d03a8f28f8b4f4b9ed2854d24cc6` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/usb_disconnected.wav` | `117820e12fa13067ed41e22ca6ea3fd2c16ecfb316cad26c873e4aea87679c2f` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |
| `main/sound/woodpecker.wav` | `0b364793f90b7b3761ffc96e0053c3d4e130498add5a2af0cd37483dc7edb607` | Epidemic Sound (general upstream attribution only) | Replaced before compilation |

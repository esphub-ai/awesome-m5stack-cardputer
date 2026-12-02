# Meshtastic third-party notices

## Application

Meshtastic firmware © Meshtastic contributors, GPL-3.0, preserved in `GPL-3.0.txt`.
Upstream source: [meshtastic/firmware](https://github.com/meshtastic/firmware) release v2.7.26.54e0d8d,
commit `54e0d8d0ab2ff56b3a9ce967e53f79e49af560fb`, archive SHA-256
`f594b4c3606209845f3fc76962a398133b1947c0e2aec098358f58d6ae61450b`. The EspHub integration
(`main.cpp`, `meshtastic_core/`, including `esphub.patch`) is GPL-3.0-or-later.
Meshtastic® is a registered trademark of Meshtastic LLC. This is an unofficial port and is not endorsed by Meshtastic LLC.
Upstream branding and logo assets ship as part of the unmodified upstream source and are not altered here.

## Framework and SDK

- arduino-esp32 3.3.13 (IDF component `espressif/arduino-esp32`): LGPL-2.1, Espressif Systems and contributors. Its own transitive IDF components keep their notices in the component manager cache.
- ESP-IDF v5.5.4: Apache-2.0, Espressif Systems.
- EspHub SDK v9.1.0 (`eh_agent`): MIT.

## Libraries compiled into the firmware

Fetched at build time from the URLs below and verified by SHA-256 (`meshtastic_core/deps.cmake`). Each archive keeps its full license text and copyright headers. License identifiers come from each archive's license file or, where noted, its source headers.

| Library | License | Source archive | SHA-256 |
|---|---|---|---|
| `oled_ssd1306` | MIT | https://codeload.github.com/meshtastic/esp8266-oled-ssd1306/tar.gz/2e26010040e028baee72e2093402fa7b3c59e430 | `e36c68258f1cda5a76a902e8a0510d53bec92f7f7565e0d776268dbe55d0636a` |
| `onebutton` | BSD-3-Clause | https://codeload.github.com/meshtastic/OneButton/tar.gz/fa352d668c53f290cfa480a5f79ad422cd828c70 | `8aa3b79e633b425fa25b5cfbcb7e619a9cad51731155cea475c20b416f1b59c6` |
| `arduino_fsm` | MIT | https://codeload.github.com/meshtastic/arduino-fsm/tar.gz/7db3702bf0cfe97b783d6c72595e3f38e0b19159 | `6d423c07016f3a2f65434228fa6d13673849b43eb8f3d1d39ece3439310f35d2` |
| `tinygpsplus` | LGPL-2.1 | https://codeload.github.com/meshtastic/TinyGPSPlus/tar.gz/71a82db35f3b973440044c476d4bcdc673b104f4 | `717df01a4627cf36ea999ed5b9eb516cfe26e9ae5301e3d20c6f598382c85cce` |
| `arduinothread` | MIT | https://codeload.github.com/meshtastic/ArduinoThread/tar.gz/b841b0415721f1341ea41cccfb4adccfaf951567 | `adf4c514b7681a868c7b688a22e81d6c61a87337c8715cc396be3aae5d422420` |
| `nanopb` | Zlib | https://codeload.github.com/nanopb/nanopb/tar.gz/refs/tags/nanopb-0.4.9.1 | `0d3d090c6237d5026de2926105a5bfca505f6eaeaff01d5b0104861b2d1e2209` |
| `erriezcrc32` | MIT | https://codeload.github.com/Erriez/ErriezCRC32/tar.gz/refs/tags/1.0.1 | `f44969f0b969cd61ed91570d7d351f1016060345aa24bf4c056a08218ad9f604` |
| `nonblockingrtttl` | MIT | https://codeload.github.com/end2endzone/NonBlockingRTTTL/tar.gz/refs/tags/1.4.0 | `48fe71a79599a5fdeb9342057ecb66a970aece7c18a6dea6591b4a6f1f668e0a` |
| `pubsubclient` | MIT | https://codeload.github.com/thingsboard/pubsubclient/tar.gz/refs/tags/v2.12.1 | `eb20b4bac08a2dd9a21eefc3473bd34d8c5ab3307a15d9fbfce73aa028021555` |
| `ntpclient` | MIT | https://codeload.github.com/arduino-libraries/NTPClient/tar.gz/refs/tags/3.2.1 | `f713c6c895ea44036e68a5a4f67da6d85a648206ae338dc9fbfbd6d520cb86b0` |
| `syslog` | MIT | https://codeload.github.com/arcao/Syslog/tar.gz/refs/tags/v2.0 | `c82d8cebbdd44649d4182f606fc02e97082805a6bcd3eddfbb1a4b361a4185d8` |
| `radiolib` | MIT | https://codeload.github.com/jgromes/RadioLib/tar.gz/refs/tags/7.6.0 | `03d81a3ff5ece6ff658b0b6b88be1d21248eb1d9704bf7cdbec9c0e7bc038015` |
| `adafruit_busio` | MIT | https://codeload.github.com/adafruit/Adafruit_BusIO/tar.gz/refs/tags/1.17.4 | `59efa3acd5466e381c1b0313d5f0e824832db1bb24e4e328667e12b7d235d56d` |
| `adafruit_sensor` | Apache-2.0 | https://codeload.github.com/adafruit/Adafruit_Sensor/tar.gz/refs/tags/1.1.15 | `1763c21c969a74d69e4d29082c7458a2d474d51e5ad0e2c4803dda8e1c372d9a` |
| `adafruit_gfx` | BSD-2-Clause | https://codeload.github.com/adafruit/Adafruit-GFX-Library/tar.gz/refs/tags/1.12.6 | `3874218e5b9947ea11132cea5d6e8945f48306a5dada5b5b52f8f9ded53ee88f` |
| `adafruit_neopixel` | LGPL-3.0 | https://codeload.github.com/adafruit/Adafruit_NeoPixel/tar.gz/1.15.5 | `3aa189a5a397a13539fcb58ff297ab9dc4a4faf45115e48afd533f1337cb0f3b` |
| `adafruit_ssd1306` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_SSD1306/tar.gz/2.5.17 | `5228d4d2e915f6a4aa15b681bcd27a9f848627f7542283dd3cb3b76445a32ef9` |
| `adafruit_bmp280` | MIT | https://codeload.github.com/adafruit/Adafruit_BMP280_Library/tar.gz/refs/tags/3.0.0 | `54018faa0cb89ef25b54c79b1ab274e4010e9b2e41632446c72ac6ceed8f1241` |
| `adafruit_bmp085` | BSD-3-Clause (source headers) | https://codeload.github.com/adafruit/Adafruit-BMP085-Library/tar.gz/refs/tags/1.2.4 | `ff0965fce122d5115052e5c1295c515155a4cf2658a60186293f6dae3ddcbc5d` |
| `adafruit_bme280` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_BME280_Library/tar.gz/refs/tags/2.3.0 | `0dce42a4de868fdbf8792f710634679818aab6a3600b6acdecad907357db5379` |
| `adafruit_dps310` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_DPS310/tar.gz/refs/tags/1.1.6 | `9eec3c0081a0a34e0d521b31945a8b767be1dc09a16e720e196d9d8f470218ba` |
| `adafruit_sh110x` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_SH110x/tar.gz/refs/tags/2.1.14 | `8daa557e49decdcbc25efa83cd66b10b5d10e2915481ddc26d61647a69bd2d57` |
| `adafruit_mcp9808` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_MCP9808_Library/tar.gz/refs/tags/2.0.2 | `31032fb44a01b6dad4d196a952f6b8d02309b39435ce23eeb50ff200ff6e874e` |
| `adafruit_ina260` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_INA260/tar.gz/refs/tags/1.5.3 | `4c723044c25c2d1753d0f6221b42d55e191c06740771993f661266b196fc4503` |
| `adafruit_ina219` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_INA219/tar.gz/refs/tags/1.2.3 | `463624fe54d80b19a96a12d694487c53e8780ddaa152ab332baadd736e8a3e1d` |
| `adafruit_mpu6050` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_MPU6050/tar.gz/refs/tags/2.2.9 | `cfbb254be192ff91c613dbc767b0dc188bfbbd16eb9aceea2978847446f8c7a2` |
| `adafruit_lis3dh` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_LIS3DH/tar.gz/refs/tags/1.3.0 | `f2fc7eb6f362509004487495304edd2e15a56d0f937ee2aa23450095f671f4b5` |
| `adafruit_ahtx0` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_AHTX0/tar.gz/refs/tags/2.0.6 | `0137f5bee4b884fb404aa9f2e071f8d81e109c70a43b83e86da7d6004a39273b` |
| `adafruit_lsm6ds` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_LSM6DS/tar.gz/refs/tags/4.7.4 | `9c2c511a42f712a6533192269a0aaf986729161650501c43f3a8f7f49359fe42` |
| `adafruit_tsl2591` | BSD-3-Clause (source headers) | https://codeload.github.com/adafruit/Adafruit_TSL2591_Library/tar.gz/refs/tags/1.4.5 | `684a4b5637c5ea40ee6c7c9afe2a7b5e40d6d82ac8b83d520253c529bd4d0e17` |
| `emotibit_mlx90632` | MIT | https://codeload.github.com/EmotiBit/EmotiBit_MLX90632/tar.gz/refs/tags/v1.0.8 | `91581cbfb7bddd73a1bbbc8dcaf918041ac7ab481abd42073715a05db49717e5` |
| `adafruit_mlx90614` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit-MLX90614-Library/tar.gz/refs/tags/2.1.6 | `736806493d13ca96a1e79ff63c77c589693427edebf81f36d6c0021139450df8` |
| `ina3221` | MIT | https://codeload.github.com/sgtwilko/INA3221/tar.gz/bb03d7e9bfcc74fc798838a54f4f99738f29fc6a | `3cdf783def781e9ec85a29b8984669590e8cb5f6e1bb8c109aa1c0b831a3d216` |
| `qmc5883l` | GPL-3.0 | https://codeload.github.com/mprograms/QMC5883LCompass/tar.gz/refs/tags/v1.2.3 | `9cdc1fc3c2d07d4d6dfb74d6cd86eb78f8362b3d9767914d3ed2b012d21f9825` |
| `dfrobot_rtu` | MIT | https://codeload.github.com/DFRobot/DFRobot_RTU/tar.gz/refs/tags/V1.0.6 | `2a267a434fc85bbab92a920a3ec0d6206a1765c263eee32f64ca776227191eff` |
| `dfrobot_rainfall` | MIT | https://codeload.github.com/DFRobot/DFRobot_RainfallSensor/tar.gz/38fea5e02b40a5430be6dab39a99a6f6347d667e | `2111e5e78600b58517aa3c3f3a2435bc76f7ccd9a8d9fdb5c0c3b789bade84e7` |
| `ina226` | MIT | https://codeload.github.com/RobTillaart/INA226/tar.gz/refs/tags/0.6.6 | `d2bab490c34499994959bf0ca5429aa1d1506443b05634906e034d4c2048001b` |
| `sparkfun_max3010x` | MIT | https://codeload.github.com/sparkfun/SparkFun_MAX3010x_Sensor_Library/tar.gz/refs/tags/v1.1.2 | `4dba7e2edfdd38100be0565905c02d7d668cf539d67f85d252d44bb98e71e3c9` |
| `sparkfun_icm20948` | MIT (SparkFun) with InvenSense DMP firmware image | https://codeload.github.com/sparkfun/SparkFun_ICM-20948_ArduinoLibrary/tar.gz/refs/tags/v1.3.2 | `e69eacf4b177ee7b5f84d3fbc75ba33f9d8b9028a9a62e06f994448e6f6bb6d4` |
| `icm42670p` | BSD-3-Clause | https://codeload.github.com/tdk-invn-oss/motion.arduino.ICM42670P/tar.gz/refs/tags/1.0.8 | `7315808876cfce0deea14f5beca6cbde3bfced587e8c8488e472d8fec6f68e20` |
| `adafruit_ltr390` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_LTR390/tar.gz/refs/tags/1.1.2 | `32881e6a56a07b80e3a06f72532b0a262da0c03d2f102295bf1212e7b018785e` |
| `adafruit_pct2075` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_PCT2075/tar.gz/refs/tags/1.0.6 | `afd4d318d360c0d74efbe93303849f0f218de17601444bd469706785cdfcc40e` |
| `dfrobot_bmm150` | MIT | https://codeload.github.com/DFRobot/DFRobot_BMM150/tar.gz/refs/tags/V1.0.0 | `61dd7a084f49c38305579a67c73d7f7dc7a3894bc0f35a6a696cc9d37fd1d78a` |
| `sparkfun_mmc5983ma` | MIT | https://codeload.github.com/sparkfun/SparkFun_MMC5983MA_Magnetometer_Arduino_Library/tar.gz/v1.1.5 | `25b9d75be288ce2a9b6ec419d7fc7f5839c55389b3ac52a8e6188323651f0277` |
| `adafruit_tsl2561` | BSD-3-Clause (source headers) | https://codeload.github.com/adafruit/Adafruit_TSL2561/tar.gz/refs/tags/1.1.3 | `cc2f1e88b767843effb26f0fafd3e380bb1fb2e3172cc9355591ed3ef32a0628` |
| `bh1750_we` | MIT | https://codeload.github.com/wollewald/BH1750_WE/tar.gz/refs/tags/1.1.10 | `776292afcb91594eb215672619d8954bc6b6c085572190d502d8be18708241ca` |
| `adafruit_shtc3` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_SHTC3/tar.gz/refs/tags/1.0.2 | `a9fbb5d026578cf7b12d6bb1904f2eb80cab87b54572bdba98858f66214de9e8` |
| `adafruit_bmp3xx` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_BMP3XX/tar.gz/refs/tags/2.1.6 | `22623af0f378fe38472f762b8ad48fdf1435ef32b06304ea743a91cfd3e292ef` |
| `adafruit_max1704x` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_MAX1704X/tar.gz/refs/tags/1.0.3 | `6843a4733cac116a3aa87df1ca0e4d5629c5c6fc06580217c5537a6577ff7911` |
| `adafruit_lps2x` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_LPS2X/tar.gz/refs/tags/2.0.6 | `e79e20100e25bf53bfb04908d5a7e1ac5502e4739f5703c84e2fb921f648b7b7` |
| `adafruit_sht31` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_SHT31/tar.gz/refs/tags/2.2.2 | `fd32c2eaa484e391627d83594e104727d9f09d4da289d895a65533afaa5ebab8` |
| `adafruit_veml7700` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_VEML7700/tar.gz/refs/tags/2.1.6 | `4ba8061e2e21b3bc934caac2fc283f7cd834c590f886d0803fdcb426dde85aa9` |
| `adafruit_sht4x` | BSD-3-Clause | https://codeload.github.com/adafruit/Adafruit_SHT4X/tar.gz/refs/tags/1.0.5 | `00dd359342f152e774d10257751552978247284da1b973e6cb6c8c3d6cec82cc` |
| `sparkfun_nau7802` | MIT | https://codeload.github.com/sparkfun/SparkFun_Qwiic_Scale_NAU7802_Arduino_Library/tar.gz/refs/tags/v1.0.6 | `711c1250bee2703389afbe9a4f592480b44ad140417d1f90c22e07dcdd8c8245` |
| `dfrobot_lark` | MIT | https://codeload.github.com/meshtastic/DFRobot_LarkWeatherStation/tar.gz/4de3a9cadef0f6a5220a8a906cf9775b02b0040d | `b727a0e543f91834297e38a382487fda7a50f5c25ca6fe01b67f4729ff3bedc6` |
| `sensirion_core` | BSD-3-Clause | https://codeload.github.com/Sensirion/arduino-core/tar.gz/refs/tags/0.7.3 | `64854932b97a95f811fcba97251cd8c54c87811bf31f965bc82b11cc2b9ccbe4` |
| `sensirion_scd4x` | BSD-3-Clause | https://codeload.github.com/Sensirion/arduino-i2c-scd4x/tar.gz/refs/tags/1.1.0 | `1df71fcf9e1d93f3e4b53cad6db9876fb4228ca90d3d9f2febb4d6da634e876b` |
| `sensirion_sfa3x` | BSD-3-Clause | https://codeload.github.com/Sensirion/arduino-i2c-sfa3x/tar.gz/refs/tags/1.0.0 | `f0fb7cfdb4d90156727d6c7813867a860411ae43f541f5b4ed124227fc0cad09` |
| `sensirion_scd30` | BSD-3-Clause | https://codeload.github.com/Sensirion/arduino-i2c-scd30/tar.gz/1.1.1 | `5ed1e0b82f95ec1e830d174e707fe3481f83fa940c26a4f5abcd05c9f638c82a` |
| `adafruit_bme680` | BSD-3-Clause (source headers) | https://codeload.github.com/adafruit/Adafruit_BME680/tar.gz/refs/tags/2.0.6 | `2f38cc1ac97b811cf464bf99093bc3b00278760bccc62ecad8e45f02e28c03d5` |
| `codec2` | LGPL-2.1 (codec2) as distributed in the GPL-3.0 meshtastic/ESP32_Codec2 fork | https://codeload.github.com/meshtastic/ESP32_Codec2/tar.gz/633326c78ac251c059ab3a8c430fcdf25b41672f | `129020ad59392f2100192b3e5429452261572c7598c1d9f89997c5c8b8b38142` |
| `st7789` | MIT | https://codeload.github.com/meshtastic/st7789/tar.gz/92bae2e4a307afb430c3b0bc3d661c55ee1565f0 | `112e0482af189b2dd607f5d5549b597b604b64f7b3f4175930002d18a61a7656` |
| `audio_driver` | GPL-3.0 | https://codeload.github.com/pschatzmann/arduino-audio-driver/tar.gz/v0.2.1 | `a997aa8035010901e841d8531b648296433d82bee5e643c7cafd2be62b6acd9e` |
| `esp8266audio` | GPL-3.0 | https://codeload.github.com/meshtastic/ESP8266Audio/tar.gz/343024632ee78d6216907b2353fc943a62422d80 | `11b69722d5a827fa5436ceff78c768e72b3599bc8356a272e3c0f67730f19702` |
| `crypto` | MIT | https://dl.registry.platformio.org/libraries/6f/36/f9ce91fdd8ca9ab69583b89471c57d81ca6791b55a48c126ac1d04640d7d/Crypto-0.4.0.tar.gz | `1867740aad0d61bdcbac25f6dbc8eefe6eed9e7b37f48d9d0b9d80500ad431e0` |
| `xpowerslib` | MIT | https://dl.registry.platformio.org/libraries/e8/62/58c225f806d8b68565e8641e59b45e165bf69b5b25005ca0252f203ba202/XPowersLib-0.3.3.tar.gz | `a2fe2a606f7e7869f26c28187dcdf2b0283194bbdbf26b65646f07d38bd451b1` |
| `closedcube_opt3001` | MIT | https://dl.registry.platformio.org/libraries/79/4f/4496d10e8f79924393b5e557553e3a05844e8c7ea1fba8b82f6b9e6bd724/ClosedCubeOPT3001-1.1.2.tar.gz | `95d3878e32ead6be60ade8636e0de8758244f1386f7d643e9130e54b1f73d8b4` |

## Not distributed

- **Bosch BSEC2** (`environmental_extra`): proprietary Bosch license, not GPL-compatible. Upstream's own `environmental_extra_no_bsec` alternative (Adafruit_BME680) is used.
- **ESP8266SAM 1.1.0**: its README states the code cannot be put under any open-source license (it relies on a "fair use" claim). It is not fetched or linked, and `readAloud` text-to-speech is compiled out.
- **NimBLE-Arduino 1.4.3, libpax, esp32_https_server**: excluded for IDF 5 / Arduino 3 compatibility (see README.md), not for license reasons.
- No upstream release binaries, littlefs images or web UI bundles are redistributed by this project.

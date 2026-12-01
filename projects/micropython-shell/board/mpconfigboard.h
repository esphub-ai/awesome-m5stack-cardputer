// SPDX-License-Identifier: MIT
#define MICROPY_HW_BOARD_NAME "EspHub Cardputer ADV Shell"
#define MICROPY_HW_MCU_NAME "ESP32S3"
#define MICROPY_HW_ENABLE_UART_REPL (1)
#define MICROPY_HW_I2C0_SCL (9)
#define MICROPY_HW_I2C0_SDA (8)
// Deliberate compatibility choice: Python, RTC, VFS and native TLS all use Unix.
#define MICROPY_EPOCH_IS_1970 (1)
// ADV has no PSRAM. Keep split GC heap; do not enable BLE's large host/controller.
#define MICROPY_PY_BLUETOOTH (0)

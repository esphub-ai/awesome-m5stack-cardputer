// SPDX-License-Identifier: MIT
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "eh_agent.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t eh_nvs_init(void);

#if defined(BOARD_ID) && BOARD_ID == 24
/* M5Stack Cardputer-Adv (BOARD_ID == 24):
 * Keyboard controller is TCA8418 on internal I2C (SDA=GPIO8, SCL=GPIO9, addr=0x34).
 * Top-left Esc / '`' key is physical matrix (R0, C0) -> logical (row=0, col=0).
 *
 * Uses minimal open-drain GPIO bit-bang I2C (~100 kHz) instead of ESP-IDF's
 * legacy driver/i2c.h or driver/i2c_master.h so projects using either I2C
 * driver stack never hit a driver_ng/legacy runtime conflict.
 */
#define CP_I2C_SDA GPIO_NUM_8
#define CP_I2C_SCL GPIO_NUM_9
#define CP_TCA8418_ADDR 0x34

static inline void cp_i2c_delay(void) {
    esp_rom_delay_us(5);
}

static inline void cp_i2c_start(void) {
    gpio_set_level(CP_I2C_SDA, 1);
    gpio_set_level(CP_I2C_SCL, 1);
    cp_i2c_delay();
    gpio_set_level(CP_I2C_SDA, 0);
    cp_i2c_delay();
    gpio_set_level(CP_I2C_SCL, 0);
    cp_i2c_delay();
}

static inline void cp_i2c_stop(void) {
    gpio_set_level(CP_I2C_SDA, 0);
    cp_i2c_delay();
    gpio_set_level(CP_I2C_SCL, 1);
    cp_i2c_delay();
    gpio_set_level(CP_I2C_SDA, 1);
    cp_i2c_delay();
}

static inline bool cp_i2c_write_byte(uint8_t byte) {
    for (int i = 7; i >= 0; --i) {
        gpio_set_level(CP_I2C_SDA, (byte >> i) & 1);
        cp_i2c_delay();
        gpio_set_level(CP_I2C_SCL, 1);
        cp_i2c_delay();
        gpio_set_level(CP_I2C_SCL, 0);
        cp_i2c_delay();
    }
    gpio_set_level(CP_I2C_SDA, 1);  // release SDA for ACK
    cp_i2c_delay();
    gpio_set_level(CP_I2C_SCL, 1);
    cp_i2c_delay();
    bool ack = (gpio_get_level(CP_I2C_SDA) == 0);
    gpio_set_level(CP_I2C_SCL, 0);
    cp_i2c_delay();
    return ack;
}

static inline uint8_t cp_i2c_read_byte(bool send_ack) {
    uint8_t val = 0;
    gpio_set_level(CP_I2C_SDA, 1);
    for (int i = 7; i >= 0; --i) {
        cp_i2c_delay();
        gpio_set_level(CP_I2C_SCL, 1);
        cp_i2c_delay();
        if (gpio_get_level(CP_I2C_SDA)) {
            val |= (uint8_t)(1U << i);
        }
        gpio_set_level(CP_I2C_SCL, 0);
    }
    gpio_set_level(CP_I2C_SDA, send_ack ? 0 : 1);
    cp_i2c_delay();
    gpio_set_level(CP_I2C_SCL, 1);
    cp_i2c_delay();
    gpio_set_level(CP_I2C_SCL, 0);
    gpio_set_level(CP_I2C_SDA, 1);
    cp_i2c_delay();
    return val;
}

static inline bool cp_tca_write_reg(uint8_t reg, uint8_t val) {
    cp_i2c_start();
    bool ok = cp_i2c_write_byte((uint8_t)(CP_TCA8418_ADDR << 1)) &&
              cp_i2c_write_byte(reg) &&
              cp_i2c_write_byte(val);
    cp_i2c_stop();
    return ok;
}

static inline bool cp_tca_read_reg(uint8_t reg, uint8_t *out) {
    cp_i2c_start();
    bool ok = cp_i2c_write_byte((uint8_t)(CP_TCA8418_ADDR << 1)) &&
              cp_i2c_write_byte(reg);
    if (!ok) {
        cp_i2c_stop();
        return false;
    }
    cp_i2c_start();
    ok = cp_i2c_write_byte((uint8_t)((CP_TCA8418_ADDR << 1) | 1));
    if (ok) {
        *out = cp_i2c_read_byte(false);
    }
    cp_i2c_stop();
    return ok;
}

static inline bool cp_adv_is_esc_held(void) {
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << CP_I2C_SDA) | (1ULL << CP_I2C_SCL),
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    if (gpio_config(&io) != ESP_OK) {
        return false;
    }
    gpio_set_level(CP_I2C_SDA, 1);
    gpio_set_level(CP_I2C_SCL, 1);
    esp_rom_delay_us(20);

    /* Recover I2C bus in case RST occurred mid-transaction while TCA8418 held SDA low. */
    if (gpio_get_level(CP_I2C_SDA) == 0) {
        for (int i = 0; i < 9 && gpio_get_level(CP_I2C_SDA) == 0; ++i) {
            gpio_set_level(CP_I2C_SCL, 0);
            cp_i2c_delay();
            gpio_set_level(CP_I2C_SCL, 1);
            cp_i2c_delay();
        }
        cp_i2c_stop();
    }

    /* Configure TCA8418 R0 as output LOW, C0 as input with pull-up (static scan
     * so a key already held before power-on is reliably detected). */
    bool ok = cp_tca_write_reg(0x1D, 0x00) &&  /* KP_GPIO_1 = GPIO mode */
              cp_tca_write_reg(0x1E, 0x00) &&  /* KP_GPIO_2 = GPIO mode */
              cp_tca_write_reg(0x1F, 0x00) &&  /* KP_GPIO_3 = GPIO mode */
              cp_tca_write_reg(0x2C, 0x00) &&  /* GPIO_PULL_1 = pull-ups enabled */
              cp_tca_write_reg(0x2D, 0x00) &&  /* GPIO_PULL_2 = pull-ups enabled */
              cp_tca_write_reg(0x17, 0x00) &&  /* GPIO_DAT_OUT_1 = 0 (R0 LOW) */
              cp_tca_write_reg(0x24, 0x00) &&  /* GPIO_DIR_2 = C0..C7 input */
              cp_tca_write_reg(0x23, 0x01);    /* GPIO_DIR_1 = R0 output */
    if (!ok) {
        gpio_reset_pin(CP_I2C_SDA);
        gpio_reset_pin(CP_I2C_SCL);
        return false;
    }

    esp_rom_delay_us(50);
    uint8_t stat2 = 0xFF;
    bool held = cp_tca_read_reg(0x15 /* GPIO_DAT_STAT_2 */, &stat2) && ((stat2 & 0x01) == 0);

    /* Early exit on normal boot (<1 ms); only debounce 50 ms if Esc is pressed. */
    if (held) {
        for (int i = 0; i < 5; ++i) {
            vTaskDelay(pdMS_TO_TICKS(10));
            stat2 = 0xFF;
            if (!cp_tca_read_reg(0x15, &stat2) || (stat2 & 0x01) != 0) {
                held = false;
                break;
            }
        }
    }

    /* Restore TCA8418 R0 back to input and release I2C pins cleanly. */
    (void)cp_tca_write_reg(0x23, 0x00);
    gpio_reset_pin(CP_I2C_SDA);
    gpio_reset_pin(CP_I2C_SCL);
    return held;
}
#endif

#if defined(BOARD_ID) && BOARD_ID == 14
/* M5Stack Cardputer v1.1 (BOARD_ID == 14):
 * 74HC138 address lines: GPIO 8 (bit0), GPIO 9 (bit1), GPIO 11 (bit2).
 * Input columns: {13, 15, 3, 4, 5, 6, 7}.
 * Top-left Esc / '`' key is (i=7 -> 8=1, 9=1, 11=1; j=0 -> GPIO 13 active-low).
 */
static inline bool cp_v1_is_esc_held(void) {
    const gpio_config_t out_cfg = {
        .pin_bit_mask = (1ULL << GPIO_NUM_8) | (1ULL << GPIO_NUM_9) | (1ULL << GPIO_NUM_11),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    const gpio_config_t in_cfg = {
        .pin_bit_mask = (1ULL << GPIO_NUM_13),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    if (gpio_config(&out_cfg) != ESP_OK || gpio_config(&in_cfg) != ESP_OK) {
        return false;
    }

    gpio_set_level(GPIO_NUM_8, 1);
    gpio_set_level(GPIO_NUM_9, 1);
    gpio_set_level(GPIO_NUM_11, 1);
    esp_rom_delay_us(20);

    bool held = (gpio_get_level(GPIO_NUM_13) == 0);
    if (held) {
        for (int i = 0; i < 5; ++i) {
            vTaskDelay(pdMS_TO_TICKS(10));
            if (gpio_get_level(GPIO_NUM_13) != 0) {
                held = false;
                break;
            }
        }
    }

    gpio_reset_pin(GPIO_NUM_8);
    gpio_reset_pin(GPIO_NUM_9);
    gpio_reset_pin(GPIO_NUM_11);
    gpio_reset_pin(GPIO_NUM_13);
    return held;
}
#endif

/* Check the physical EspHub Bootloader recovery key at boot.
 * - Both Cardputer (BOARD_ID == 14) and Cardputer-Adv (BOARD_ID == 24):
 *   hold the top-left Esc ('`' / '~') key while powering on or pressing RST.
 * - Normal boots when Esc is not pressed return immediately (< 1 ms).
 * - If held for ~50 ms, initializes NVS and calls eh_enter_bootloader()
 *   to reboot straight into EspHub Bootloader mode (distinct from holding G0,
 *   which enters ESP32-S3 hardware ROM download mode).
 */
static inline void cardputer_check_bootloader_button(void) {
    bool held = false;
#if defined(BOARD_ID) && BOARD_ID == 24
    held = cp_adv_is_esc_held();
#elif defined(BOARD_ID) && BOARD_ID == 14
    held = cp_v1_is_esc_held();
#else
    return;
#endif

    if (!held) {
        return;
    }

    ESP_LOGW("cardputer_boot", "Bootloader key (Esc/'`') held at boot; entering EspHub bootloader");
    esp_err_t err = eh_nvs_init();
    if (err != ESP_OK) {
        ESP_LOGE("cardputer_boot", "eh_nvs_init failed: %s", esp_err_to_name(err));
        return;
    }
    err = eh_enter_bootloader();
    if (err != ESP_OK) {
        ESP_LOGE("cardputer_boot", "eh_enter_bootloader failed: %s", esp_err_to_name(err));
    }
}

#ifdef __cplusplus
}
#endif

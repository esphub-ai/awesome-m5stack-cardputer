#include "nfc_st25r.h"

#include <cstdio>
#include <cstring>
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char* TAG = "nfc";

namespace {
// Official M5Stack Cap CC1101 (U219) ST25R3916 pins on Cardputer-Adv
constexpr gpio_num_t PIN_NFC_CS = GPIO_NUM_6;
constexpr gpio_num_t PIN_NFC_IRQ = GPIO_NUM_4;

// SPI Opcodes
constexpr uint8_t OP_WRITE_REG = 0x00;
constexpr uint8_t OP_READ_REG = 0x40;
constexpr uint8_t OP_LOAD_FIFO = 0x80;
constexpr uint8_t OP_READ_FIFO = 0x9F;

// Space A Registers
constexpr uint8_t REG_IO_CFG1 = 0x00;
constexpr uint8_t REG_IO_CFG2 = 0x01;
constexpr uint8_t REG_OP_CTRL = 0x02;
constexpr uint8_t REG_MODE = 0x03;
constexpr uint8_t REG_BITRATE = 0x04;
constexpr uint8_t REG_ISO14443A = 0x05;
constexpr uint8_t REG_RX_CFG1 = 0x0B;
constexpr uint8_t REG_RX_CFG2 = 0x0C;
constexpr uint8_t REG_NRT1 = 0x10;
constexpr uint8_t REG_NRT2 = 0x11;
constexpr uint8_t REG_MASK_MAIN_INT = 0x16;
constexpr uint8_t REG_MASK_TIMER_INT = 0x17;
constexpr uint8_t REG_MASK_ERR_INT = 0x18;
constexpr uint8_t REG_MAIN_INT = 0x1A;
constexpr uint8_t REG_TIMER_INT = 0x1B;
constexpr uint8_t REG_ERR_INT = 0x1C;
constexpr uint8_t REG_FIFO_STAT1 = 0x1E;
constexpr uint8_t REG_FIFO_STAT2 = 0x1F;
constexpr uint8_t REG_NTX1 = 0x22;
constexpr uint8_t REG_NTX2 = 0x23;
constexpr uint8_t REG_TX_DRIVER = 0x28;
constexpr uint8_t REG_IC_IDENTITY = 0x3F;

// Direct Commands
constexpr uint8_t CMD_SET_DEFAULT = 0xC1;
constexpr uint8_t CMD_STOP_ALL = 0xC2;
constexpr uint8_t CMD_TX_WITH_CRC = 0xC4;
constexpr uint8_t CMD_TX_NO_CRC = 0xC5;
constexpr uint8_t CMD_TX_WUPA = 0xC7;
constexpr uint8_t CMD_ADJUST_REGULATORS = 0xD6;
constexpr uint8_t CMD_CLEAR_FIFO = 0xDB;

// Main IRQ bits
constexpr uint8_t IRQ_MAIN_OSC = 0x80;
constexpr uint8_t IRQ_MAIN_TXE = 0x08;
constexpr uint8_t IRQ_MAIN_RXE = 0x10;
constexpr uint8_t IRQ_TIMER_NRE = 0x40;

const char* ndefUriPrefix(uint8_t code) {
    switch (code) {
        case 0x01: return "http://www.";
        case 0x02: return "https://www.";
        case 0x03: return "http://";
        case 0x04: return "https://";
        case 0x05: return "tel:";
        case 0x06: return "mailto:";
        default: return "";
    }
}
}  // namespace

bool St25r3916Nfc::begin(spi_host_device_t host) {
    gpio_config_t irq_cfg = {};
    irq_cfg.pin_bit_mask = (1ULL << PIN_NFC_IRQ);
    irq_cfg.mode = GPIO_MODE_INPUT;
    gpio_config(&irq_cfg);

    spi_device_interface_config_t dev_cfg = {};
    dev_cfg.clock_speed_hz = 2 * 1000 * 1000;
    dev_cfg.mode = 1;  // ST25R3916 requires SPI Mode 1 (CPOL=0, CPHA=1)
    dev_cfg.spics_io_num = PIN_NFC_CS;
    dev_cfg.queue_size = 2;
    dev_cfg.cs_ena_pretrans = 2;
    dev_cfg.cs_ena_posttrans = 2;

    esp_err_t err = spi_bus_add_device(host, &dev_cfg, &spi_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "spi_bus_add_device failed: %s", esp_err_to_name(err));
        return false;
    }

    vTaskDelay(pdMS_TO_TICKS(10));
    uint8_t id = 0;
    for (int attempt = 0; attempt < 5; ++attempt) {
        id = readReg(REG_IC_IDENTITY);
        ic_type_ = (id >> 3) & 0x1F;
        ic_rev_ = id & 0x07;
        if (ic_type_ == 0x05 && ic_rev_ != 0) break;
        vTaskDelay(pdMS_TO_TICKS(15));
    }

    ESP_LOGI(TAG, "Probe IC_IDENTITY=0x%02X (type=0x%02X rev=%u)", id, ic_type_, ic_rev_);
    if (ic_type_ != 0x05) {
        ESP_LOGW(TAG, "ST25R3916 not detected on SPI (CS=%d)", (int)PIN_NFC_CS);
        ready_ = false;
        return false;
    }

    // Power-on & default reset
    directCmd(CMD_STOP_ALL);
    writeReg(REG_OP_CTRL, 0x00);
    vTaskDelay(pdMS_TO_TICKS(2));
    directCmd(CMD_SET_DEFAULT);
    vTaskDelay(pdMS_TO_TICKS(2));

    // IO Config for SPI + 3.3V supply (sup3V=1, disable MCU_CLK)
    writeReg(REG_IO_CFG1, 0x07);
    writeReg(REG_IO_CFG2, 0x80);
    writeReg(REG_TX_DRIVER, 0x00);  // full drive strength

    // Unmask key interrupts so status registers update reliably
    writeReg(REG_MASK_MAIN_INT, 0x00);
    writeReg(REG_MASK_TIMER_INT, 0x00);
    writeReg(REG_MASK_ERR_INT, 0x00);

    // Enable oscillator & regulators
    writeReg(REG_OP_CTRL, 0x80);  // en = 1
    vTaskDelay(pdMS_TO_TICKS(12));
    directCmd(CMD_ADJUST_REGULATORS);
    vTaskDelay(pdMS_TO_TICKS(5));

    // Configure ISO14443A 106 kbps initiator
    writeReg(REG_MODE, 0x08);      // om = ISO14443A
    writeReg(REG_BITRATE, 0x00);   // 106 kbps tx/rx
    writeReg(REG_ISO14443A, 0x00);
    writeReg(REG_RX_CFG1, 0x08);
    writeReg(REG_RX_CFG2, 0x2D);
    writeReg(REG_NRT1, 0x00);
    writeReg(REG_NRT2, 0x60);      // ~4.5ms no-response timer

    clearInterrupts();
    field_on_ = false;
    ready_ = true;
    ESP_LOGI(TAG, "ST25R3916 initialized (rev %u)", ic_rev_);
    return true;
}

void St25r3916Nfc::writeReg(uint8_t reg, uint8_t val) {
    if (!spi_) return;
    spi_transaction_t t = {};
    t.length = 16;
    t.tx_data[0] = static_cast<uint8_t>(OP_WRITE_REG | (reg & 0x3F));
    t.tx_data[1] = val;
    t.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
    spi_device_polling_transmit(spi_, &t);
}

uint8_t St25r3916Nfc::readReg(uint8_t reg) {
    if (!spi_) return 0;
    spi_transaction_t t = {};
    t.length = 16;
    t.tx_data[0] = static_cast<uint8_t>(OP_READ_REG | (reg & 0x3F));
    t.tx_data[1] = 0x00;
    t.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
    spi_device_polling_transmit(spi_, &t);
    return t.rx_data[1];
}

void St25r3916Nfc::directCmd(uint8_t cmd) {
    if (!spi_) return;
    spi_transaction_t t = {};
    t.length = 8;
    t.tx_data[0] = cmd;
    t.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
    spi_device_polling_transmit(spi_, &t);
}

void St25r3916Nfc::writeFifo(const uint8_t* data, size_t len) {
    if (!spi_ || len == 0 || len > 60) return;
    uint8_t txbuf[64];
    txbuf[0] = OP_LOAD_FIFO;
    std::memcpy(txbuf + 1, data, len);
    spi_transaction_t t = {};
    t.length = (len + 1) * 8;
    t.tx_buffer = txbuf;
    spi_device_polling_transmit(spi_, &t);
}

size_t St25r3916Nfc::readFifo(uint8_t* out, size_t max_len) {
    if (!spi_ || max_len == 0) return 0;
    uint8_t count = readReg(REG_FIFO_STAT1);
    if (count == 0) return 0;
    size_t to_read = (count > max_len) ? max_len : count;
    if (to_read > 60) to_read = 60;
    uint8_t txbuf[64] = {};
    uint8_t rxbuf[64] = {};
    txbuf[0] = OP_READ_FIFO;
    spi_transaction_t t = {};
    t.length = (to_read + 1) * 8;
    t.tx_buffer = txbuf;
    t.rx_buffer = rxbuf;
    spi_device_polling_transmit(spi_, &t);
    std::memcpy(out, rxbuf + 1, to_read);
    return to_read;
}

void St25r3916Nfc::clearInterrupts() {
    (void)readReg(REG_MAIN_INT);
    (void)readReg(REG_TIMER_INT);
    (void)readReg(REG_ERR_INT);
}

void St25r3916Nfc::setField(bool on) {
    if (!ready_) return;
    if (on == field_on_) return;
    if (on) {
        writeReg(REG_MODE, 0x08);
        writeReg(REG_BITRATE, 0x00);
        writeReg(REG_ISO14443A, 0x00);
        writeReg(REG_OP_CTRL, 0xC8);  // en | rx_en | tx_en
        vTaskDelay(pdMS_TO_TICKS(6));
    } else {
        directCmd(CMD_STOP_ALL);
        writeReg(REG_OP_CTRL, 0x80);  // keep osc on, field off
    }
    clearInterrupts();
    field_on_ = on;
}

bool St25r3916Nfc::sendShortCmd(uint8_t direct_cmd, uint8_t* rx, size_t& rx_len, uint32_t timeout_ms) {
    rx_len = 0;
    directCmd(CMD_CLEAR_FIFO);
    clearInterrupts();
    directCmd(direct_cmd);

    int64_t deadline = esp_timer_get_time() + static_cast<int64_t>(timeout_ms) * 1000;
    while (esp_timer_get_time() < deadline) {
        uint8_t mi = readReg(REG_MAIN_INT);
        uint8_t ti = readReg(REG_TIMER_INT);
        if (mi & IRQ_MAIN_RXE) {
            rx_len = readFifo(rx, 32);
            return rx_len > 0;
        }
        if (ti & IRQ_TIMER_NRE) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    return false;
}

bool St25r3916Nfc::transceive(const uint8_t* tx, size_t tx_len, uint8_t* rx, size_t& rx_len,
                              bool with_crc, uint32_t timeout_ms) {
    rx_len = 0;
    directCmd(CMD_CLEAR_FIFO);
    clearInterrupts();

    // Set number of transmitted bytes (bits [12:3] = byte count)
    writeReg(REG_NTX1, static_cast<uint8_t>((tx_len >> 5) & 0xFF));
    writeReg(REG_NTX2, static_cast<uint8_t>((tx_len << 3) & 0xF8));
    writeFifo(tx, tx_len);
    directCmd(with_crc ? CMD_TX_WITH_CRC : CMD_TX_NO_CRC);

    int64_t deadline = esp_timer_get_time() + static_cast<int64_t>(timeout_ms) * 1000;
    while (esp_timer_get_time() < deadline) {
        uint8_t mi = readReg(REG_MAIN_INT);
        uint8_t ti = readReg(REG_TIMER_INT);
        if (mi & IRQ_MAIN_RXE) {
            rx_len = readFifo(rx, 32);
            return rx_len > 0;
        }
        if (ti & IRQ_TIMER_NRE) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    return false;
}

void St25r3916Nfc::classifyTag(const uint8_t atqa[2], uint8_t sak, uint8_t uid_len,
                               char* out, size_t out_sz) {
    if (sak == 0x00) {
        std::snprintf(out, out_sz, "NTAG / Ultralight");
    } else if (sak == 0x08) {
        std::snprintf(out, out_sz, "MIFARE Classic 1K");
    } else if (sak == 0x18) {
        std::snprintf(out, out_sz, "MIFARE Classic 4K");
    } else if (sak == 0x09) {
        std::snprintf(out, out_sz, "MIFARE Mini");
    } else if (sak == 0x20) {
        if (atqa[0] == 0x44 && atqa[1] == 0x03) {
            std::snprintf(out, out_sz, "MIFARE DESFire");
        } else {
            std::snprintf(out, out_sz, "ISO-DEP / SmartCard");
        }
    } else if (sak == 0x28 || sak == 0x38) {
        std::snprintf(out, out_sz, "JCOP / Bank Card");
    } else if (sak == 0x60) {
        std::snprintf(out, out_sz, "Phone / HCE");
    } else {
        std::snprintf(out, out_sz, "ISO14443A (%uB)", uid_len);
    }
}

bool St25r3916Nfc::readType2Ndef(char* out_text, size_t max_len) {
    out_text[0] = '\0';
    uint8_t mem[48] = {};
    int total = 0;
    for (uint8_t page = 4; page <= 12; page += 4) {
        uint8_t cmd[2] = {0x30, page};
        uint8_t rx[32] = {};
        size_t rx_len = 0;
        if (!transceive(cmd, 2, rx, rx_len, true, 12) || rx_len < 16) break;
        std::memcpy(mem + total, rx, 16);
        total += 16;
    }
    if (total < 8) return false;

    // Parse Type 2 TLV for NDEF Message (tag 0x03)
    int pos = 0;
    while (pos + 2 < total) {
        uint8_t tlv_t = mem[pos++];
        if (tlv_t == 0x00) continue;
        if (tlv_t == 0xFE) break;
        uint8_t tlv_l = mem[pos++];
        if (tlv_t != 0x03) {
            pos += tlv_l;
            continue;
        }
        if (pos + 4 >= total) break;
        uint8_t hdr = mem[pos++];
        uint8_t type_len = mem[pos++];
        bool sr = (hdr & 0x10) != 0;
        bool il = (hdr & 0x08) != 0;
        uint8_t pay_len = sr ? mem[pos++] : 0;
        if (!sr) break;
        uint8_t id_len = il ? mem[pos++] : 0;
        if (type_len == 1 && pos < total) {
            char rec_type = static_cast<char>(mem[pos]);
            pos += type_len + id_len;
            if (pos >= total) break;
            if (rec_type == 'U' && pay_len >= 1) {
                const char* prefix = ndefUriPrefix(mem[pos]);
                int copy_len = pay_len - 1;
                if (pos + 1 + copy_len > total) copy_len = total - (pos + 1);
                if (copy_len < 0) copy_len = 0;
                std::snprintf(out_text, max_len, "%s%.*s", prefix, copy_len,
                              reinterpret_cast<const char*>(mem + pos + 1));
                return true;
            }
            if (rec_type == 'T' && pay_len >= 2) {
                uint8_t lang_len = mem[pos] & 0x3F;
                int start = pos + 1 + lang_len;
                int copy_len = pay_len - 1 - lang_len;
                if (start + copy_len > total) copy_len = total - start;
                if (copy_len > 0) {
                    std::snprintf(out_text, max_len, "%.*s", copy_len,
                                  reinterpret_cast<const char*>(mem + start));
                    return true;
                }
            }
        }
        break;
    }
    return false;
}

bool St25r3916Nfc::pollTag(NfcTagInfo& out) {
    out = {};
    if (!ready_) return false;
    if (!field_on_) setField(true);

    // 1) WUPA (7-bit short frame 0x52) -> ATQA (2 bytes)
    writeReg(REG_ISO14443A, 0x00);
    uint8_t rx[32] = {};
    size_t rx_len = 0;
    if (!sendShortCmd(CMD_TX_WUPA, rx, rx_len, 10) || rx_len < 2) {
        return false;
    }
    out.atqa[0] = rx[0];
    out.atqa[1] = rx[1];

    // 2) CL1 Anticollision (93 20) -> 5 bytes (UID0..3 + BCC)
    writeReg(REG_ISO14443A, 0x01);  // antcl=1
    uint8_t ac1[2] = {0x93, 0x20};
    if (!transceive(ac1, 2, rx, rx_len, false, 10) || rx_len < 5) {
        writeReg(REG_ISO14443A, 0x00);
        return false;
    }
    uint8_t cl1[5];
    std::memcpy(cl1, rx, 5);
    writeReg(REG_ISO14443A, 0x00);

    // 3) CL1 Select (93 70 + 5 bytes) -> SAK
    uint8_t sel1[7] = {0x93, 0x70, cl1[0], cl1[1], cl1[2], cl1[3], cl1[4]};
    if (!transceive(sel1, 7, rx, rx_len, true, 10) || rx_len < 1) {
        return false;
    }
    uint8_t sak = rx[0];

    if (cl1[0] == 0x88 || (sak & 0x04) != 0) {
        // 7-byte UID: Cascade Level 2
        out.uid[0] = cl1[1];
        out.uid[1] = cl1[2];
        out.uid[2] = cl1[3];

        writeReg(REG_ISO14443A, 0x01);
        uint8_t ac2[2] = {0x95, 0x20};
        if (!transceive(ac2, 2, rx, rx_len, false, 10) || rx_len < 5) {
            writeReg(REG_ISO14443A, 0x00);
            return false;
        }
        uint8_t cl2[5];
        std::memcpy(cl2, rx, 5);
        writeReg(REG_ISO14443A, 0x00);

        uint8_t sel2[7] = {0x95, 0x70, cl2[0], cl2[1], cl2[2], cl2[3], cl2[4]};
        if (!transceive(sel2, 7, rx, rx_len, true, 10) || rx_len < 1) {
            return false;
        }
        sak = rx[0];
        out.uid[3] = cl2[0];
        out.uid[4] = cl2[1];
        out.uid[5] = cl2[2];
        out.uid[6] = cl2[3];
        out.uid_len = 7;
    } else {
        std::memcpy(out.uid, cl1, 4);
        out.uid_len = 4;
    }

    out.sak = sak;
    out.valid = true;
    out.timestamp_ms = static_cast<uint32_t>(esp_timer_get_time() / 1000);

    // Format UID string
    char* p = out.uid_str;
    for (uint8_t i = 0; i < out.uid_len; ++i) {
        p += std::snprintf(p, sizeof(out.uid_str) - (p - out.uid_str),
                           (i + 1 < out.uid_len) ? "%02X:" : "%02X", out.uid[i]);
    }
    classifyTag(out.atqa, out.sak, out.uid_len, out.type_name, sizeof(out.type_name));

    if (out.sak == 0x00) {
        readType2Ndef(out.ndef_text, sizeof(out.ndef_text));
    }

    // Halt tag politely (50 00)
    uint8_t hlta[2] = {0x50, 0x00};
    transceive(hlta, 2, rx, rx_len, true, 4);
    return true;
}

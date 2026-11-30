#include "cc1101.h"

#include <cmath>
#include <cstring>
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char* TAG = "cc1101";

namespace {
// Official M5Stack Cap CC1101 (U219) on Cardputer-Adv
constexpr gpio_num_t PIN_CS = GPIO_NUM_5;
constexpr gpio_num_t PIN_GDO0 = GPIO_NUM_15;
constexpr gpio_num_t PIN_RF_SW0 = GPIO_NUM_13;

// CC1101 strobes
constexpr uint8_t CMD_SRES = 0x30;
constexpr uint8_t CMD_SRX = 0x34;
constexpr uint8_t CMD_SIDLE = 0x36;
constexpr uint8_t CMD_SFRX = 0x3A;

// CC1101 config registers
constexpr uint8_t REG_IOCFG2 = 0x00;
constexpr uint8_t REG_IOCFG0 = 0x02;
constexpr uint8_t REG_PKTCTRL0 = 0x08;
constexpr uint8_t REG_FSCTRL1 = 0x0B;
constexpr uint8_t REG_FSCTRL0 = 0x0C;
constexpr uint8_t REG_FREQ2 = 0x0D;
constexpr uint8_t REG_FREQ1 = 0x0E;
constexpr uint8_t REG_FREQ0 = 0x0F;
constexpr uint8_t REG_MDMCFG4 = 0x10;
constexpr uint8_t REG_MDMCFG3 = 0x11;
constexpr uint8_t REG_MDMCFG2 = 0x12;
constexpr uint8_t REG_MDMCFG1 = 0x13;
constexpr uint8_t REG_MDMCFG0 = 0x14;
constexpr uint8_t REG_DEVIATN = 0x15;
constexpr uint8_t REG_MCSM1 = 0x17;
constexpr uint8_t REG_MCSM0 = 0x18;
constexpr uint8_t REG_FOCCFG = 0x19;
constexpr uint8_t REG_AGCCTRL2 = 0x1B;
constexpr uint8_t REG_AGCCTRL1 = 0x1C;
constexpr uint8_t REG_AGCCTRL0 = 0x1D;
constexpr uint8_t REG_FREND1 = 0x21;
constexpr uint8_t REG_FREND0 = 0x22;
constexpr uint8_t REG_FSCAL3 = 0x23;
constexpr uint8_t REG_FSCAL2 = 0x24;
constexpr uint8_t REG_FSCAL1 = 0x25;
constexpr uint8_t REG_FSCAL0 = 0x26;
constexpr uint8_t REG_TEST2 = 0x2C;
constexpr uint8_t REG_TEST1 = 0x2D;
constexpr uint8_t REG_TEST0 = 0x2E;

// CC1101 status registers (must OR with 0xC0 to read)
constexpr uint8_t STAT_PARTNUM = 0x30;
constexpr uint8_t STAT_VERSION = 0x31;
constexpr uint8_t STAT_RSSI = 0x34;

// GDO2 config values for Cap CC1101 RF_SW1
constexpr uint8_t GDO_HW_LOW = 0x2F;   // RF_SW1 = 0
constexpr uint8_t GDO_HW_HIGH = 0x6F;  // RF_SW1 = 1 (inverted HW_TO_0)

// Lock-free ISR ring buffer for GDO0 OOK pulse widths (microseconds)
constexpr size_t kRingSize = 512;
volatile uint16_t s_pulse_ring[kRingSize];
volatile uint32_t s_ring_head = 0;
volatile uint32_t s_ring_tail = 0;
volatile int64_t s_last_edge_us = 0;

void IRAM_ATTR gdo0_isr_handler(void* /*arg*/) {
    int64_t now = esp_timer_get_time();
    int64_t dt = now - s_last_edge_us;
    s_last_edge_us = now;
    if (dt < 40) return;
    if (dt > 60000) dt = 60000;
    uint32_t next = (s_ring_head + 1) % kRingSize;
    if (next != s_ring_tail) {
        s_pulse_ring[s_ring_head] = static_cast<uint16_t>(dt);
        s_ring_head = next;
    }
}
}  // namespace

const RfBandPreset Cc1101Radio::kBands[Cc1101Radio::kNumBands] = {
    {"433 ISM", "433.0-434.8M", 433.00f, 434.80f, 433.92f},
    {"433 WIDE", "430.0-440.0M", 430.00f, 440.00f, 433.92f},
    {"SONDE403", "400.0-406.0M", 400.00f, 406.00f, 403.00f},
    {"SAT 436", "435.0-438.0M", 435.00f, 438.00f, 436.50f},
    {"315 ISM", "314.0-316.0M", 314.00f, 316.00f, 315.00f},
    {"868 ISM", "868.0-869.6M", 868.00f, 869.60f, 868.35f},
};

bool Cc1101Radio::begin(spi_host_device_t host) {
    // Configure RF_SW0 and GDO0
    gpio_config_t sw_cfg = {};
    sw_cfg.pin_bit_mask = (1ULL << PIN_RF_SW0);
    sw_cfg.mode = GPIO_MODE_OUTPUT;
    gpio_config(&sw_cfg);
    gpio_set_level(PIN_RF_SW0, 1);  // Default 433MHz (SW0=1)

    gpio_config_t gdo_cfg = {};
    gdo_cfg.pin_bit_mask = (1ULL << PIN_GDO0);
    gdo_cfg.mode = GPIO_MODE_INPUT;
    gdo_cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gdo_cfg.pull_up_en = GPIO_PULLUP_DISABLE;
    gdo_cfg.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&gdo_cfg);

    spi_device_interface_config_t dev_cfg = {};
    dev_cfg.clock_speed_hz = 4 * 1000 * 1000;
    dev_cfg.mode = 0;
    dev_cfg.spics_io_num = PIN_CS;
    dev_cfg.queue_size = 2;
    dev_cfg.cs_ena_pretrans = 2;
    dev_cfg.cs_ena_posttrans = 2;

    esp_err_t err = spi_bus_add_device(host, &dev_cfg, &spi_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "spi_bus_add_device failed: %s", esp_err_to_name(err));
        return false;
    }

    // Reset CC1101
    vTaskDelay(pdMS_TO_TICKS(5));
    strobe(CMD_SRES);
    vTaskDelay(pdMS_TO_TICKS(10));

    partnum_ = readStatus(STAT_PARTNUM);
    version_ = readStatus(STAT_VERSION);
    ESP_LOGI(TAG, "Probe PARTNUM=0x%02X VERSION=0x%02X", partnum_, version_);

    if (version_ == 0x00 || version_ == 0xFF) {
        ESP_LOGW(TAG, "CC1101 not detected on SPI (CS=%d)", (int)PIN_CS);
        ready_ = false;
        return false;
    }

    ready_ = true;
    configSpectrumBase();
    selectRfSwitch(kBands[band_idx_].center_mhz);
    setIdle();
    return true;
}

void Cc1101Radio::strobe(uint8_t cmd) {
    if (!spi_) return;
    spi_transaction_t t = {};
    t.length = 8;
    t.tx_data[0] = cmd;
    t.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
    spi_device_polling_transmit(spi_, &t);
}

void Cc1101Radio::writeReg(uint8_t addr, uint8_t val) {
    if (!spi_) return;
    spi_transaction_t t = {};
    t.length = 16;
    t.tx_data[0] = addr & 0x3F;
    t.tx_data[1] = val;
    t.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
    spi_device_polling_transmit(spi_, &t);
}

uint8_t Cc1101Radio::readReg(uint8_t addr) {
    if (!spi_) return 0;
    spi_transaction_t t = {};
    t.length = 16;
    t.tx_data[0] = static_cast<uint8_t>(0x80 | (addr & 0x3F));
    t.tx_data[1] = 0x00;
    t.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
    spi_device_polling_transmit(spi_, &t);
    return t.rx_data[1];
}

uint8_t Cc1101Radio::readStatus(uint8_t addr) {
    if (!spi_) return 0;
    spi_transaction_t t = {};
    t.length = 16;
    t.tx_data[0] = static_cast<uint8_t>(0xC0 | (addr & 0x3F));
    t.tx_data[1] = 0x00;
    t.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
    spi_device_polling_transmit(spi_, &t);
    return t.rx_data[1];
}

void Cc1101Radio::selectRfSwitch(float freq_mhz) {
    bool sw0 = true;
    bool sw1 = false;
    if (freq_mhz < 370.0f) {
        // 315 MHz
        sw0 = false;
        sw1 = true;
    } else if (freq_mhz < 600.0f) {
        // 433 MHz (covers 387-464 MHz including 403MHz sonde & 436MHz sat)
        sw0 = true;
        sw1 = false;
    } else {
        // 868 / 915 MHz
        sw0 = true;
        sw1 = true;
    }
    gpio_set_level(PIN_RF_SW0, sw0 ? 1 : 0);
    if (ready_) {
        writeReg(REG_IOCFG2, sw1 ? GDO_HW_HIGH : GDO_HW_LOW);
    }
}

void Cc1101Radio::setFrequency(float freq_mhz) {
    // f_carrier = (26 MHz / 2^16) * FREQ
    uint32_t reg = static_cast<uint32_t>((static_cast<double>(freq_mhz) * 65536.0) / 26.0 + 0.5);
    writeReg(REG_FREQ2, static_cast<uint8_t>((reg >> 16) & 0xFF));
    writeReg(REG_FREQ1, static_cast<uint8_t>((reg >> 8) & 0xFF));
    writeReg(REG_FREQ0, static_cast<uint8_t>(reg & 0xFF));
}

int8_t Cc1101Radio::readRssiDbm() {
    uint8_t raw = readStatus(STAT_RSSI);
    int16_t signed_val = (raw >= 128) ? (static_cast<int16_t>(raw) - 256) : static_cast<int16_t>(raw);
    int16_t dbm = (signed_val / 2) - 74;
    if (dbm < -125) dbm = -125;
    if (dbm > 0) dbm = 0;
    return static_cast<int8_t>(dbm);
}

void Cc1101Radio::configSpectrumBase() {
    if (!ready_) return;
    strobe(CMD_SIDLE);
    strobe(CMD_SFRX);
    writeReg(REG_FSCTRL1, 0x06);
    writeReg(REG_FSCTRL0, 0x00);
    // ~203 kHz RX filter BW, ~10 kbps DRATE (fast RSSI response)
    writeReg(REG_MDMCFG4, 0x88);
    writeReg(REG_MDMCFG3, 0x93);
    // ASK/OOK, no sync word, no preamble
    writeReg(REG_MDMCFG2, 0x30);
    writeReg(REG_MDMCFG1, 0x02);
    writeReg(REG_MDMCFG0, 0xF8);
    writeReg(REG_DEVIATN, 0x34);
    writeReg(REG_PKTCTRL0, 0x32);  // Async serial
    writeReg(REG_MCSM1, 0x30);
    writeReg(REG_MCSM0, 0x18);     // Auto-cal IDLE->RX
    writeReg(REG_FOCCFG, 0x16);
    writeReg(REG_AGCCTRL2, 0x07);
    writeReg(REG_AGCCTRL1, 0x00);
    writeReg(REG_AGCCTRL0, 0x91);
    writeReg(REG_FREND1, 0x56);
    writeReg(REG_FREND0, 0x11);
    writeReg(REG_FSCAL3, 0xE9);
    writeReg(REG_FSCAL2, 0x2A);
    writeReg(REG_FSCAL1, 0x00);
    writeReg(REG_FSCAL0, 0x1F);
    writeReg(REG_TEST2, 0x81);
    writeReg(REG_TEST1, 0x35);
    writeReg(REG_TEST0, 0x09);
}

void Cc1101Radio::setBand(int band_idx) {
    band_idx_ = ((band_idx % kNumBands) + kNumBands) % kNumBands;
    if (!ready_) return;
    selectRfSwitch(kBands[band_idx_].center_mhz);
    if (ook_active_) {
        enterOokSnifferMode(kBands[band_idx_].center_mhz);
    }
}

void Cc1101Radio::setIdle() {
    if (!ready_) return;
    if (ook_active_) {
        leaveOokSnifferMode();
    }
    strobe(CMD_SIDLE);
}

void Cc1101Radio::enterSpectrumMode() {
    if (!ready_) return;
    if (ook_active_) {
        leaveOokSnifferMode();
    }
    configSpectrumBase();
    selectRfSwitch(kBands[band_idx_].center_mhz);
}

void Cc1101Radio::sweepSpectrum(int8_t out_rssi[kBins], float& peak_mhz, int8_t& peak_dbm) {
    peak_dbm = -125;
    peak_mhz = kBands[band_idx_].start_mhz;
    if (!ready_) {
        for (int i = 0; i < kBins; ++i) out_rssi[i] = -120;
        return;
    }

    const auto& b = kBands[band_idx_];
    selectRfSwitch(b.center_mhz);
    float step = (b.end_mhz - b.start_mhz) / static_cast<float>(kBins - 1);

    for (int i = 0; i < kBins; ++i) {
        float f = b.start_mhz + step * static_cast<float>(i);
        strobe(CMD_SIDLE);
        setFrequency(f);
        strobe(CMD_SRX);
        esp_rom_delay_us(950);
        int8_t r = readRssiDbm();
        out_rssi[i] = r;
        if (r > peak_dbm) {
            peak_dbm = r;
            peak_mhz = f;
        }
    }
    strobe(CMD_SIDLE);
}

void Cc1101Radio::enterOokSnifferMode(float freq_mhz) {
    if (!ready_) return;
    leaveOokSnifferMode();

    ook_freq_mhz_ = freq_mhz;
    configSpectrumBase();
    selectRfSwitch(freq_mhz);
    writeReg(REG_IOCFG0, 0x0D);   // Async serial data output on GDO0
    writeReg(REG_MDMCFG4, 0x87);  // ~203 kHz RX BW
    writeReg(REG_AGCCTRL2, 0x07);
    writeReg(REG_AGCCTRL1, 0x00);
    writeReg(REG_AGCCTRL0, 0x91);
    setFrequency(freq_mhz);

    s_ring_head = 0;
    s_ring_tail = 0;
    s_last_edge_us = esp_timer_get_time();

    esp_err_t isr_err = gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
    if (isr_err != ESP_OK && isr_err != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "gpio_install_isr_service: %s", esp_err_to_name(isr_err));
    }
    gpio_set_intr_type(PIN_GDO0, GPIO_INTR_ANYEDGE);
    gpio_isr_handler_add(PIN_GDO0, gdo0_isr_handler, nullptr);
    gpio_intr_enable(PIN_GDO0);

    strobe(CMD_SRX);
    ook_active_ = true;
    ESP_LOGI(TAG, "OOK Sniffer active at %.2f MHz", freq_mhz);
}

void Cc1101Radio::leaveOokSnifferMode() {
    if (!ook_active_) return;
    gpio_intr_disable(PIN_GDO0);
    gpio_isr_handler_remove(PIN_GDO0);
    gpio_set_intr_type(PIN_GDO0, GPIO_INTR_DISABLE);
    strobe(CMD_SIDLE);
    ook_active_ = false;
}

bool Cc1101Radio::pollOokSniffer(OokCapture& out_capture, int8_t& live_rssi_dbm) {
    if (!ready_ || !ook_active_) {
        live_rssi_dbm = -120;
        return false;
    }

    live_rssi_dbm = readRssiDbm();

    // Drain ring buffer into local array
    uint16_t buf[256];
    int n = 0;
    while (s_ring_tail != s_ring_head && n < 256) {
        buf[n++] = s_pulse_ring[s_ring_tail];
        s_ring_tail = (s_ring_tail + 1) % kRingSize;
    }
    if (n < 16) return false;

    // 1) Try to decode EV1527 / PT2262 24-bit fixed code (sync gap 4..25 ms + 48 edges)
    for (int i = 0; i + 49 <= n; ++i) {
        if (buf[i] < 3800 || buf[i] > 28000) continue;

        uint16_t min_p = 65535, max_p = 0;
        bool valid_range = true;
        for (int k = 1; k <= 48; ++k) {
            uint16_t p = buf[i + k];
            if (p < 120 || p > 3200) {
                valid_range = false;
                break;
            }
            if (p < min_p) min_p = p;
            if (p > max_p) max_p = p;
        }
        if (!valid_range || max_p < min_p * 2) continue;

        uint16_t thresh = (min_p + max_p) / 2;
        uint32_t code = 0;
        bool pair_ok = true;
        for (int bit = 0; bit < 24; ++bit) {
            uint16_t p0 = buf[i + 1 + bit * 2];
            uint16_t p1 = buf[i + 2 + bit * 2];
            bool b0 = (p0 > thresh);
            bool b1 = (p1 > thresh);
            if (b0 == b1) {
                pair_ok = false;
                break;
            }
            code = (code << 1) | (b0 ? 1U : 0U);
        }
        if (pair_ok && code != 0 && code != 0xFFFFFF) {
            out_capture = {};
            out_capture.valid = true;
            out_capture.is_ev1527 = true;
            out_capture.code = code;
            out_capture.pulses = 48;
            out_capture.avg_us = thresh;
            out_capture.rssi_dbm = live_rssi_dbm;
            out_capture.timestamp_ms = static_cast<uint32_t>(esp_timer_get_time() / 1000);
            out_capture.freq_mhz = ook_freq_mhz_;
            out_capture.preview_len = 32;
            for (int k = 0; k < 32; ++k) out_capture.preview_us[k] = buf[i + 1 + k];
            ESP_LOGI(TAG, "Decoded EV1527/PT2262: 0x%06lX (RSSI %d dBm)",
                     (unsigned long)code, (int)live_rssi_dbm);
            return true;
        }
    }

    // 2) Otherwise report a strong raw OOK burst if RSSI is above noise floor
    if (live_rssi_dbm > -82 && n >= 24) {
        uint32_t sum = 0;
        int clean = 0;
        for (int i = 0; i < n; ++i) {
            if (buf[i] >= 120 && buf[i] <= 4000) {
                sum += buf[i];
                clean++;
            }
        }
        if (clean >= 20) {
            out_capture = {};
            out_capture.valid = true;
            out_capture.is_ev1527 = false;
            out_capture.pulses = static_cast<uint16_t>(clean);
            out_capture.avg_us = static_cast<uint16_t>(sum / clean);
            out_capture.rssi_dbm = live_rssi_dbm;
            out_capture.timestamp_ms = static_cast<uint32_t>(esp_timer_get_time() / 1000);
            out_capture.freq_mhz = ook_freq_mhz_;
            out_capture.preview_len = static_cast<uint8_t>(n > 32 ? 32 : n);
            for (int k = 0; k < out_capture.preview_len; ++k) out_capture.preview_us[k] = buf[k];
            return true;
        }
    }

    return false;
}

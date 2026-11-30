#pragma once

#include <cstdint>
#include "driver/spi_master.h"

struct RfBandPreset {
    const char* name;
    const char* subtitle;
    float start_mhz;
    float end_mhz;
    float center_mhz;  // OOK sniffer center frequency
};

struct OokCapture {
    bool valid = false;
    bool is_ev1527 = false;
    uint32_t code = 0;      // 24-bit EV1527/PT2262 code
    uint16_t pulses = 0;
    uint16_t avg_us = 0;
    int8_t rssi_dbm = -120;
    uint32_t timestamp_ms = 0;
    float freq_mhz = 433.92f;
    uint16_t preview_us[32] = {};
    uint8_t preview_len = 0;
};

class Cc1101Radio {
public:
    static constexpr int kBins = 60;
    static constexpr int kNumBands = 6;
    static const RfBandPreset kBands[kNumBands];

    bool begin(spi_host_device_t host);
    bool isReady() const { return ready_; }
    uint8_t partnum() const { return partnum_; }
    uint8_t version() const { return version_; }

    void setBand(int band_idx);
    int bandIndex() const { return band_idx_; }
    const RfBandPreset& currentBand() const { return kBands[band_idx_]; }

    // Spectrum mode
    void enterSpectrumMode();
    void sweepSpectrum(int8_t out_rssi[kBins], float& peak_mhz, int8_t& peak_dbm);

    // OOK/ASK pulse sniffer mode (GDO0 async RX)
    void enterOokSnifferMode(float freq_mhz);
    void leaveOokSnifferMode();
    bool pollOokSniffer(OokCapture& out_capture, int8_t& live_rssi_dbm);

    void setIdle();

private:
    void selectRfSwitch(float freq_mhz);
    void strobe(uint8_t cmd);
    void writeReg(uint8_t addr, uint8_t val);
    uint8_t readReg(uint8_t addr);
    uint8_t readStatus(uint8_t addr);
    void setFrequency(float freq_mhz);
    int8_t readRssiDbm();
    void configSpectrumBase();

    spi_device_handle_t spi_ = nullptr;
    bool ready_ = false;
    bool ook_active_ = false;
    uint8_t partnum_ = 0;
    uint8_t version_ = 0;
    int band_idx_ = 0;
    float ook_freq_mhz_ = 433.92f;
};

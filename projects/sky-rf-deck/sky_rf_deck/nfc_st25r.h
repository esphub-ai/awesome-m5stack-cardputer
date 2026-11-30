#pragma once

#include <cstdint>
#include "driver/spi_master.h"

struct NfcTagInfo {
    bool valid = false;
    uint8_t uid[10] = {};
    uint8_t uid_len = 0;
    uint8_t atqa[2] = {};
    uint8_t sak = 0;
    char uid_str[32] = {};
    char type_name[28] = {};
    char ndef_text[64] = {};
    uint32_t timestamp_ms = 0;
};

class St25r3916Nfc {
public:
    bool begin(spi_host_device_t host);
    bool isReady() const { return ready_; }
    uint8_t icType() const { return ic_type_; }
    uint8_t icRev() const { return ic_rev_; }

    void setField(bool on);
    bool isFieldOn() const { return field_on_; }

    // Polls once for an ISO14443A tag and reads UID, SAK, card type, and NDEF (if Type 2).
    bool pollTag(NfcTagInfo& out);

private:
    void writeReg(uint8_t reg, uint8_t val);
    uint8_t readReg(uint8_t reg);
    void directCmd(uint8_t cmd);
    void writeFifo(const uint8_t* data, size_t len);
    size_t readFifo(uint8_t* out, size_t max_len);
    void clearInterrupts();
    bool transceive(const uint8_t* tx, size_t tx_len, uint8_t* rx, size_t& rx_len,
                    bool with_crc, uint32_t timeout_ms);
    bool sendShortCmd(uint8_t direct_cmd, uint8_t* rx, size_t& rx_len, uint32_t timeout_ms);
    bool readType2Ndef(char* out_text, size_t max_len);
    static void classifyTag(const uint8_t atqa[2], uint8_t sak, uint8_t uid_len,
                            char* out, size_t out_sz);

    spi_device_handle_t spi_ = nullptr;
    bool ready_ = false;
    bool field_on_ = false;
    uint8_t ic_type_ = 0;
    uint8_t ic_rev_ = 0;
};

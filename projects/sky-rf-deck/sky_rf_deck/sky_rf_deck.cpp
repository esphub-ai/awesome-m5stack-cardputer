#include <M5Unified.h>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "cc1101.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "eh_agent.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "keyboard.h"
#include "nfc_st25r.h"
#include "radar.h"

static const char* TAG = "sky_rf_deck";

namespace {
constexpr int kW = 240;
constexpr int kH = 135;

// Shared Cap SPI2 bus on Cardputer-Adv (M5GFX ST7789V2 LCD uses SPI3_HOST!)
constexpr spi_host_device_t CAP_SPI_HOST = SPI2_HOST;
constexpr gpio_num_t PIN_CAP_PWR_EN = GPIO_NUM_3;
constexpr gpio_num_t PIN_SPI_SCK = GPIO_NUM_40;
constexpr gpio_num_t PIN_SPI_MOSI = GPIO_NUM_14;
constexpr gpio_num_t PIN_SPI_MISO = GPIO_NUM_39;
constexpr gpio_num_t PIN_SD_CS = GPIO_NUM_12;
constexpr gpio_num_t PIN_CC1101_CS = GPIO_NUM_5;
constexpr gpio_num_t PIN_NFC_CS = GPIO_NUM_6;

enum class AppMode : uint8_t {
    RADAR = 0,
    RF = 1,
    NFC = 2,
};

constexpr int kWfRows = 40;
int8_t s_cur_rssi[Cc1101Radio::kBins];
int8_t s_max_rssi[Cc1101Radio::kBins];
int8_t s_wf[kWfRows][Cc1101Radio::kBins];
int s_wf_head = 0;

OokCapture s_ook_hist[3];
int s_ook_hist_cnt = 0;

NfcTagInfo s_nfc_hist[4];
int s_nfc_hist_cnt = 0;

uint16_t rssiToColor(int8_t dbm) {
    // Map -110..-35 dBm -> dark blue -> cyan -> green -> yellow -> red
    int v = dbm + 110;
    if (v < 0) v = 0;
    if (v > 75) v = 75;
    if (v < 18) return M5.Display.color565(0, v * 4, 40 + v * 9);
    if (v < 36) return M5.Display.color565(0, 72 + (v - 18) * 10, 200 - (v - 18) * 8);
    if (v < 56) return M5.Display.color565((v - 36) * 12, 240, 40 - (v - 36) * 2);
    return M5.Display.color565(255, 240 - (v - 56) * 12, 0);
}

const char* bearingToCompass(float deg) {
    static const char* kDirs[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    int idx = static_cast<int>((deg + 22.5f) / 45.0f) & 7;
    return kDirs[idx];
}

bool wifiConnected() {
    esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (!netif) netif = esp_netif_get_default_netif();
    if (!netif) return false;
    esp_netif_ip_info_t ip = {};
    return (esp_netif_get_ip_info(netif, &ip) == ESP_OK && ip.ip.addr != 0);
}

void initSharedCapSpi() {
    // Enable external 5V rail & Cap-Bus POWER_EN (GPIO 3) for Cap CC1101 (U219)
    M5.Power.setExtOutput(true);
    gpio_config_t pwr_cfg = {};
    pwr_cfg.pin_bit_mask = (1ULL << PIN_CAP_PWR_EN);
    pwr_cfg.mode = GPIO_MODE_OUTPUT;
    gpio_config(&pwr_cfg);
    gpio_set_level(PIN_CAP_PWR_EN, 1);

    // Pull all chip-select pins HIGH before initializing SPI3 to avoid bus contention
    gpio_config_t cs_cfg = {};
    cs_cfg.pin_bit_mask = (1ULL << PIN_SD_CS) | (1ULL << PIN_CC1101_CS) | (1ULL << PIN_NFC_CS);
    cs_cfg.mode = GPIO_MODE_OUTPUT;
    gpio_config(&cs_cfg);
    gpio_set_level(PIN_SD_CS, 1);
    gpio_set_level(PIN_CC1101_CS, 1);
    gpio_set_level(PIN_NFC_CS, 1);

    // Wait for Cap DC-DC buck regulator to stabilize
    vTaskDelay(pdMS_TO_TICKS(100));

    spi_bus_config_t bus_cfg = {};
    bus_cfg.sclk_io_num = PIN_SPI_SCK;
    bus_cfg.mosi_io_num = PIN_SPI_MOSI;
    bus_cfg.miso_io_num = PIN_SPI_MISO;
    bus_cfg.quadwp_io_num = -1;
    bus_cfg.quadhd_io_num = -1;
    bus_cfg.max_transfer_sz = 256;

    esp_err_t err = spi_bus_initialize(CAP_SPI_HOST, &bus_cfg, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "CAP SPI2 init failed: %s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "Shared Cap SPI2 ready (PWR_EN=%d SCK=%d MOSI=%d MISO=%d)",
                 (int)PIN_CAP_PWR_EN, (int)PIN_SPI_SCK, (int)PIN_SPI_MOSI, (int)PIN_SPI_MISO);
    }
}

void drawTopBar(LGFX_Sprite& spr, AppMode mode, bool sound_on) {
    spr.fillRect(0, 0, kW, 15, spr.color565(12, 20, 28));
    spr.drawFastHLine(0, 15, kW, spr.color565(30, 80, 90));

    const char* labels[3] = {"1:SKY", "2:RF", "3:NFC"};
    int xs[3] = {2, 50, 92};
    int ws[3] = {44, 38, 44};
    for (int i = 0; i < 3; ++i) {
        bool active = (static_cast<int>(mode) == i);
        uint16_t bg = active ? spr.color565(0, 150, 110) : spr.color565(22, 34, 46);
        uint16_t fg = active ? TFT_BLACK : spr.color565(160, 200, 210);
        spr.fillRoundRect(xs[i], 1, ws[i], 13, 2, bg);
        spr.setTextColor(fg);
        spr.setTextSize(1);
        spr.drawString(labels[i], xs[i] + 5, 4);
    }

    // Sound icon indicator
    spr.setTextColor(sound_on ? TFT_YELLOW : spr.color565(70, 85, 95));
    spr.drawString(sound_on ? "SND" : "---", 142, 4);

    // Wi-Fi status dot
    bool wifi_ok = wifiConnected();
    spr.fillCircle(174, 7, 3, wifi_ok ? TFT_GREEN : TFT_RED);
    spr.setTextColor(wifi_ok ? TFT_GREEN : TFT_ORANGE);
    spr.drawString("W", 180, 4);

    // Battery percentage
    int bat = M5.Power.getBatteryLevel();
    if (bat < 0) bat = 0;
    if (bat > 100) bat = 100;
    char bstr[12];
    std::snprintf(bstr, sizeof(bstr), "%d%%", bat);
    spr.setTextColor(bat > 25 ? TFT_WHITE : TFT_RED);
    spr.drawRightString(bstr, kW - 3, 4);
}

void drawFooter(LGFX_Sprite& spr, const char* hint) {
    spr.fillRect(0, kH - 12, kW, 12, spr.color565(10, 16, 22));
    spr.drawFastHLine(0, kH - 12, kW, spr.color565(30, 65, 75));
    spr.setTextSize(1);
    spr.setTextColor(spr.color565(130, 185, 195));
    spr.drawString(hint, 4, kH - 10);
}

void drawRadarMode(LGFX_Sprite& spr, const RadarSnapshot& snap, int sel_idx, float sweep_deg) {
    constexpr int cx = 57;
    constexpr int cy = 69;
    constexpr int R = 48;

    // Scope background & concentric range rings
    spr.fillCircle(cx, cy, R, spr.color565(2, 18, 10));
    uint16_t grid = spr.color565(12, 68, 36);
    spr.drawCircle(cx, cy, R, spr.color565(0, 145, 75));
    spr.drawCircle(cx, cy, (R * 2) / 3, grid);
    spr.drawCircle(cx, cy, R / 3, grid);
    spr.drawFastHLine(cx - R, cy, R * 2, grid);
    spr.drawFastVLine(cx, cy - R, R * 2, grid);

    // Cardinal N marker
    spr.setTextSize(1);
    spr.setTextColor(spr.color565(0, 200, 100));
    spr.drawString("N", cx - 2, cy - R + 2);

    // Rotating phosphor sweep trail
    for (int k = 0; k < 5; ++k) {
        float ang = (sweep_deg - k * 5.0f - 90.0f) * 3.14159265f / 180.0f;
        int sx = cx + static_cast<int>(std::cos(ang) * (R - 1));
        int sy = cy + static_cast<int>(std::sin(ang) * (R - 1));
        uint16_t col = spr.color565(0, 220 - k * 38, 100 - k * 18);
        spr.drawLine(cx, cy, sx, sy, col);
    }

    // Plot aircraft blips with heading ticks
    for (int i = 0; i < snap.count; ++i) {
        const auto& ac = snap.list[i];
        float frac = ac.dist_km / snap.range_km;
        if (frac > 0.96f) continue;
        float rad = (ac.bearing_deg - 90.0f) * 3.14159265f / 180.0f;
        int px = cx + static_cast<int>(std::cos(rad) * frac * (R - 3));
        int py = cy + static_cast<int>(std::sin(rad) * frac * (R - 3));

        bool is_sel = (i == sel_idx);
        uint16_t blip = is_sel ? TFT_YELLOW : TFT_GREEN;

        // Heading vector
        float hrad = (ac.heading_deg - 90.0f) * 3.14159265f / 180.0f;
        int hx = px + static_cast<int>(std::cos(hrad) * (is_sel ? 7.0f : 5.0f));
        int hy = py + static_cast<int>(std::sin(hrad) * (is_sel ? 7.0f : 5.0f));
        spr.drawLine(px, py, hx, hy, blip);
        spr.fillCircle(px, py, is_sel ? 2 : 1, blip);
        if (is_sel) {
            spr.drawCircle(px, py, 5, TFT_CYAN);
        }
    }

    // Right telemetry panel
    constexpr int px = 114;
    spr.drawFastVLine(px - 3, 16, kH - 28, spr.color565(25, 65, 55));

    char line[64];
    spr.setTextSize(1);
    spr.setTextColor(TFT_CYAN);
    std::snprintf(line, sizeof(line), "%.12s %dkm", snap.city, static_cast<int>(snap.range_km));
    spr.drawString(line, px, 19);

    spr.setTextColor(snap.fetching ? TFT_YELLOW : spr.color565(120, 220, 150));
    std::snprintf(line, sizeof(line), "%.16s [%.10s]", snap.status, snap.source);
    spr.drawString(line, px, 29);
    spr.drawFastHLine(px, 39, kW - px - 2, spr.color565(25, 70, 55));

    if (snap.count > 0 && sel_idx >= 0 && sel_idx < snap.count) {
        const auto& ac = snap.list[sel_idx];
        spr.setTextColor(TFT_YELLOW);
        spr.setTextSize(2);
        std::snprintf(line, sizeof(line), "%.9s", ac.callsign[0] ? ac.callsign : ac.flight);
        spr.drawString(line, px, 43);

        spr.setTextSize(1);
        spr.setTextColor(TFT_WHITE);
        if (ac.origin[0] && ac.dest[0]) {
            std::snprintf(line, sizeof(line), "%s->%s  %s", ac.origin, ac.dest, ac.type);
        } else {
            std::snprintf(line, sizeof(line), "TYPE:%s %s",
                          ac.type[0] ? ac.type : "?", ac.reg);
        }
        spr.drawString(line, px, 62);

        const char* vs = (ac.vspeed_fpm > 250) ? "^" : ((ac.vspeed_fpm < -250) ? "v" : "-");
        spr.setTextColor(spr.color565(120, 240, 180));
        std::snprintf(line, sizeof(line), "ALT:%ldft %s", (long)ac.alt_ft, vs);
        spr.drawString(line, px, 74);

        std::snprintf(line, sizeof(line), "SPD:%dkt HDG:%03d", ac.speed_kt, ac.heading_deg);
        spr.drawString(line, px, 85);

        spr.setTextColor(TFT_CYAN);
        std::snprintf(line, sizeof(line), "DST:%.1fkm %s", ac.dist_km,
                      bearingToCompass(ac.bearing_deg));
        spr.drawString(line, px, 96);

        spr.setTextColor(spr.color565(150, 175, 185));
        std::snprintf(line, sizeof(line), "#%d/%d %s", sel_idx + 1, snap.count, ac.reg);
        spr.drawString(line, px, 108);
    } else {
        spr.setTextColor(spr.color565(140, 170, 160));
        spr.drawString("No flights in", px, 50);
        spr.drawString("current range.", px, 62);
        spr.setTextColor(TFT_YELLOW);
        spr.drawString("Press C: City", px, 78);
        spr.drawString("Press =: +Rng", px, 90);
    }

    drawFooter(spr, "C:City -=:Rng ,/:Sel R:Ref");
}

void drawRfSpectrumMode(LGFX_Sprite& spr, const Cc1101Radio& radio,
                        float peak_mhz, int8_t peak_dbm) {
    if (!radio.isReady()) {
        spr.setTextSize(1);
        spr.setTextColor(TFT_ORANGE);
        spr.drawString("CC1101 NOT DETECTED!", 16, 40);
        spr.setTextColor(TFT_WHITE);
        spr.drawString("Check Cap CC1101 (U219)", 16, 56);
        spr.drawString("SPI: CS=5 GDO0=15 SW0=13", 16, 70);
        drawFooter(spr, "TAB:Mode  G0:Next");
        return;
    }

    const auto& band = radio.currentBand();
    char hdr[48];
    spr.setTextSize(1);
    spr.setTextColor(TFT_CYAN);
    std::snprintf(hdr, sizeof(hdr), "%s (%s)", band.name, band.subtitle);
    spr.drawString(hdr, 4, 18);

    spr.setTextColor(peak_dbm > -75 ? TFT_YELLOW : TFT_GREEN);
    std::snprintf(hdr, sizeof(hdr), "PK:%.2fM %ddBm", peak_mhz, (int)peak_dbm);
    spr.drawRightString(hdr, kW - 4, 18);

    // Spectrum plot (y=29..76, h=47)
    constexpr int sx0 = 0;
    constexpr int sy_top = 29;
    constexpr int sh = 47;
    constexpr int bin_w = kW / Cc1101Radio::kBins;  // 240 / 60 = 4 px

    spr.drawFastHLine(0, sy_top + sh, kW, spr.color565(35, 65, 80));
    for (int i = 0; i < Cc1101Radio::kBins; ++i) {
        int h = (s_cur_rssi[i] + 115) * sh / 80;
        if (h < 1) h = 1;
        if (h > sh) h = sh;
        int x = sx0 + i * bin_w;
        spr.fillRect(x, sy_top + sh - h, bin_w - 1, h, rssiToColor(s_cur_rssi[i]));

        // Peak hold marker
        int mh = (s_max_rssi[i] + 115) * sh / 80;
        if (mh < 1) mh = 1;
        if (mh > sh) mh = sh;
        spr.drawFastHLine(x, sy_top + sh - mh, bin_w - 1, TFT_CYAN);
    }

    // Waterfall (y=79..119, 40 rows)
    constexpr int wy0 = 79;
    for (int r = 0; r < kWfRows; ++r) {
        int idx = (s_wf_head - 1 - r + kWfRows * 2) % kWfRows;
        int y = wy0 + r;
        for (int i = 0; i < Cc1101Radio::kBins; ++i) {
            spr.drawFastHLine(i * bin_w, y, bin_w, rssiToColor(s_wf[idx][i]));
        }
    }

    drawFooter(spr, "B:Band O:OOK H:Clr M:Geiger");
}

void drawRfOokMode(LGFX_Sprite& spr, const Cc1101Radio& radio, int8_t live_rssi) {
    const auto& band = radio.currentBand();
    char line[48];
    spr.setTextSize(1);
    spr.setTextColor(TFT_CYAN);
    std::snprintf(line, sizeof(line), "OOK SNIFFER %.2f MHz", band.center_mhz);
    spr.drawString(line, 4, 18);

    // Live RSSI meter bar
    std::snprintf(line, sizeof(line), "%ddBm", (int)live_rssi);
    spr.setTextColor(live_rssi > -75 ? TFT_YELLOW : TFT_GREEN);
    spr.drawRightString(line, kW - 4, 18);

    int rlen = (live_rssi + 115) * (kW - 8) / 80;
    if (rlen < 2) rlen = 2;
    if (rlen > kW - 8) rlen = kW - 8;
    spr.drawRect(4, 29, kW - 8, 7, spr.color565(40, 80, 90));
    spr.fillRect(5, 30, rlen - 2, 5, rssiToColor(live_rssi));

    if (s_ook_hist_cnt > 0 && s_ook_hist[0].valid) {
        const auto& cap = s_ook_hist[0];
        if (cap.is_ev1527) {
            spr.setTextColor(TFT_GREEN);
            spr.setTextSize(2);
            std::snprintf(line, sizeof(line), "0x%06lX", (unsigned long)cap.code);
            spr.drawString(line, 6, 40);
            spr.setTextSize(1);
            spr.setTextColor(TFT_YELLOW);
            spr.drawRightString("EV1527/2262", kW - 6, 45);
        } else {
            spr.setTextColor(TFT_YELLOW);
            spr.setTextSize(1);
            std::snprintf(line, sizeof(line), "RAW BURST: %u pulses (~%uus)",
                          cap.pulses, cap.avg_us);
            spr.drawString(line, 6, 44);
        }

        // Mini pulse oscilloscope (y=60..84)
        spr.drawRect(4, 59, kW - 8, 26, spr.color565(30, 70, 75));
        int bars = cap.preview_len;
        if (bars > 32) bars = 32;
        for (int i = 0; i < bars; ++i) {
            int bh = cap.preview_us[i] / 90;
            if (bh < 2) bh = 2;
            if (bh > 22) bh = 22;
            uint16_t col = (i & 1) ? TFT_CYAN : TFT_GREEN;
            spr.fillRect(7 + i * 7, 83 - bh, 5, bh, col);
        }

        // Previous captures
        spr.setTextSize(1);
        for (int h = 1; h < s_ook_hist_cnt && h < 3; ++h) {
            const auto& old = s_ook_hist[h];
            spr.setTextColor(spr.color565(150, 185, 190));
            if (old.is_ev1527) {
                std::snprintf(line, sizeof(line), "#%d EV1527 0x%06lX (%ddBm)",
                              h + 1, (unsigned long)old.code, (int)old.rssi_dbm);
            } else {
                std::snprintf(line, sizeof(line), "#%d RAW %up %uus (%ddBm)",
                              h + 1, old.pulses, old.avg_us, (int)old.rssi_dbm);
            }
            spr.drawString(line, 6, 88 + (h - 1) * 12);
        }
    } else {
        spr.setTextColor(spr.color565(150, 190, 180));
        spr.drawString("Listening for 433MHz OOK/ASK...", 10, 54);
        spr.drawString("Press a remote / doorbell / fob", 10, 68);
        spr.drawString("Decodes EV1527/PT2262 & raw", 10, 82);
    }

    drawFooter(spr, "O:Spectrum B:Band H:Clr M:Snd");
}

void drawNfcMode(LGFX_Sprite& spr, const St25r3916Nfc& nfc, uint32_t frame_cnt) {
    if (!nfc.isReady()) {
        spr.setTextSize(1);
        spr.setTextColor(TFT_ORANGE);
        spr.drawString("ST25R3916 NFC NOT FOUND!", 14, 40);
        spr.setTextColor(TFT_WHITE);
        spr.drawString("Check Cap CC1101 (U219)", 14, 56);
        spr.drawString("SPI Mode1: CS=6 IRQ=4", 14, 70);
        drawFooter(spr, "TAB:Mode  G0:Next");
        return;
    }

    char line[80];
    spr.setTextSize(1);
    spr.setTextColor(TFT_CYAN);
    std::snprintf(line, sizeof(line), "ST25R3916 r%u  13.56MHz", nfc.icRev());
    spr.drawString(line, 4, 18);

    // Scanning pulse dot
    bool pulse = ((frame_cnt / 4) & 1) == 0;
    spr.fillCircle(kW - 10, 21, 3, pulse ? TFT_GREEN : spr.color565(0, 70, 40));

    if (s_nfc_hist_cnt > 0 && s_nfc_hist[0].valid) {
        const auto& tag = s_nfc_hist[0];
        spr.fillRoundRect(4, 30, kW - 8, 52, 3, spr.color565(14, 30, 38));
        spr.drawRoundRect(4, 30, kW - 8, 52, 3, TFT_CYAN);

        spr.setTextColor(TFT_YELLOW);
        spr.setTextSize(1);
        std::snprintf(line, sizeof(line), "UID: %s", tag.uid_str);
        spr.drawString(line, 9, 35);

        spr.setTextColor(TFT_GREEN);
        std::snprintf(line, sizeof(line), "TYPE: %s", tag.type_name);
        spr.drawString(line, 9, 48);

        spr.setTextColor(TFT_WHITE);
        std::snprintf(line, sizeof(line), "ATQA:%02X%02X  SAK:%02X",
                      tag.atqa[0], tag.atqa[1], tag.sak);
        spr.drawString(line, 9, 60);

        if (tag.ndef_text[0]) {
            spr.setTextColor(TFT_CYAN);
            std::snprintf(line, sizeof(line), "NDEF: %.28s", tag.ndef_text);
            spr.drawString(line, 9, 71);
        }

        // Recent history
        for (int i = 1; i < s_nfc_hist_cnt && i < 4; ++i) {
            spr.setTextColor(spr.color565(150, 180, 190));
            std::snprintf(line, sizeof(line), "%d. %.14s (%.11s)",
                          i + 1, s_nfc_hist[i].uid_str, s_nfc_hist[i].type_name);
            spr.drawString(line, 6, 86 + (i - 1) * 11);
        }
    } else {
        spr.drawRoundRect(16, 40, kW - 32, 48, 4, spr.color565(0, 140, 120));
        spr.setTextColor(TFT_GREEN);
        spr.drawCentreString("READY - TAP NFC CARD", kW / 2, 52);
        spr.setTextColor(spr.color565(160, 200, 200));
        spr.drawCentreString("ISO14443A / NTAG / MIFARE", kW / 2, 68);
    }

    drawFooter(spr, "SPC:Scan H:Clr TAB:Mode");
}
}  // namespace

extern "C" void sky_rf_deck_main() {
    // EspHub Agent & Managed Wi-Fi are already started by projects/sky-rf-deck/main.cpp

    // 2) Initialize M5Unified (auto-detects Cardputer-Adv display, In_I2C, ES8311 speaker, power)
    auto cfg = M5.config();
    cfg.internal_spk = true;
    M5.begin(cfg);
    // M5GFX already configures Cardputer-Adv in 240x135 upright landscape at rotation 0;
    // only rotate if a panel initializes in portrait.
    if (M5.Display.height() > M5.Display.width()) {
        M5.Display.setRotation(1);
    }
    M5.Display.setBrightness(200);
    M5.Speaker.setVolume(96);
    ESP_LOGI(TAG, "Display ready: %dx%d rot=%d",
             (int)M5.Display.width(), (int)M5.Display.height(), (int)M5.Display.getRotation());

    // 8-bit double-buffered sprite (only 32.4 KB RAM, flicker-free)
    LGFX_Sprite spr(&M5.Display);
    spr.setColorDepth(8);
    spr.createSprite(kW, kH);

    // Splash screen
    spr.fillScreen(TFT_BLACK);
    spr.setTextColor(TFT_CYAN);
    spr.setTextSize(2);
    spr.drawCentreString("SKY & RF DECK", kW / 2, 34);
    spr.setTextSize(1);
    spr.setTextColor(TFT_GREEN);
    spr.drawCentreString("Cardputer-Adv + Cap CC1101", kW / 2, 62);
    spr.setTextColor(TFT_WHITE);
    spr.drawCentreString("Initializing SPI / RF / NFC...", kW / 2, 84);
    spr.pushSprite(0, 0);

    // 3) Init keyboard, shared SPI3, CC1101, ST25R3916, and background SkyRadar
    static CardputerKeyboard kbd;
    kbd.begin();

    initSharedCapSpi();

    static Cc1101Radio radio;
    bool cc_ok = radio.begin(CAP_SPI_HOST);

    static St25r3916Nfc nfc;
    bool nfc_ok = nfc.begin(CAP_SPI_HOST);

    ESP_LOGI(TAG, "Hardware self-test: KBD=%d CC1101=%d(v=0x%02X) NFC=%d(r=%u) FreeHeap=%lu",
             kbd.isReady(), cc_ok, radio.version(), nfc_ok, nfc.icRev(),
             (unsigned long)esp_get_free_heap_size());

    // Init spectrum arrays
    for (int i = 0; i < Cc1101Radio::kBins; ++i) {
        s_cur_rssi[i] = -115;
        s_max_rssi[i] = -115;
        for (int r = 0; r < kWfRows; ++r) s_wf[r][i] = -115;
    }

    static SkyRadar radar;
    radar.start();

    AppMode mode = AppMode::RADAR;
    bool rf_ook_mode = false;
    bool sound_on = false;
    int sel_ac = 0;
    float sweep_deg = 0.0f;
    float peak_mhz = 433.92f;
    int8_t peak_dbm = -115;
    int8_t ook_rssi = -115;
    uint32_t frame_cnt = 0;
    uint32_t last_nfc_poll_ms = 0;
    uint32_t last_geiger_ms = 0;

    auto switchMode = [&](AppMode next) {
        if (next == mode) return;
        // Cleanly release active radio/NFC field before switching
        if (mode == AppMode::RF) {
            radio.setIdle();
        } else if (mode == AppMode::NFC) {
            nfc.setField(false);
        }
        mode = next;
        radar.setPaused(mode != AppMode::RADAR);
        if (mode == AppMode::RF) {
            if (rf_ook_mode) {
                radio.enterOokSnifferMode(radio.currentBand().center_mhz);
            } else {
                radio.enterSpectrumMode();
            }
        } else if (mode == AppMode::NFC) {
            nfc.setField(true);
        } else if (mode == AppMode::RADAR) {
            radar.requestRefreshNow();
        }
        if (sound_on) M5.Speaker.tone(1800, 18);
        ESP_LOGI(TAG, "Switched mode -> %d (FreeHeap=%lu)",
                 static_cast<int>(mode), (unsigned long)esp_get_free_heap_size());
    };

    while (true) {
        M5.update();
        frame_cnt++;
        uint32_t now_ms = static_cast<uint32_t>(esp_timer_get_time() / 1000);

        // Physical G0 button cycles modes
        if (M5.BtnA.wasClicked()) {
            switchMode(static_cast<AppMode>((static_cast<int>(mode) + 1) % 3));
        }

        // Poll TCA8418 keyboard
        KeyEvent ev;
        while (kbd.poll(ev)) {
            char c = ev.ch;
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');

            if (ev.code == KeyCode::TAB) {
                switchMode(static_cast<AppMode>((static_cast<int>(mode) + 1) % 3));
                continue;
            }
            if (ev.code == KeyCode::CHAR && c == '1') { switchMode(AppMode::RADAR); continue; }
            if (ev.code == KeyCode::CHAR && c == '2') { switchMode(AppMode::RF); continue; }
            if (ev.code == KeyCode::CHAR && c == '3') { switchMode(AppMode::NFC); continue; }
            if (ev.code == KeyCode::CHAR && c == 'm') {
                sound_on = !sound_on;
                if (sound_on) M5.Speaker.tone(2200, 25);
                continue;
            }

            if (mode == AppMode::RADAR) {
                if (ev.code == KeyCode::CHAR && c == 'c') {
                    radar.nextCity();
                    sel_ac = 0;
                } else if (ev.code == KeyCode::CHAR && (c == '=' || c == '+')) {
                    radar.cycleRange(+1);
                } else if (ev.code == KeyCode::CHAR && (c == '-' || c == '_')) {
                    radar.cycleRange(-1);
                } else if (ev.code == KeyCode::UP) {
                    radar.cycleRange(-1);
                } else if (ev.code == KeyCode::DOWN) {
                    radar.cycleRange(+1);
                } else if (ev.code == KeyCode::RIGHT || ev.code == KeyCode::ENTER) {
                    sel_ac++;
                } else if (ev.code == KeyCode::LEFT) {
                    sel_ac--;
                } else if (ev.code == KeyCode::CHAR && c == 'r') {
                    radar.requestRefreshNow();
                }
            } else if (mode == AppMode::RF) {
                if (ev.code == KeyCode::CHAR && c == 'b') {
                    radio.setBand(radio.bandIndex() + 1);
                    for (int i = 0; i < Cc1101Radio::kBins; ++i) {
                        s_max_rssi[i] = -115;
                        for (int r = 0; r < kWfRows; ++r) s_wf[r][i] = -115;
                    }
                } else if (ev.code == KeyCode::CHAR && c == 'o') {
                    rf_ook_mode = !rf_ook_mode;
                    if (rf_ook_mode) {
                        radio.enterOokSnifferMode(radio.currentBand().center_mhz);
                    } else {
                        radio.enterSpectrumMode();
                    }
                } else if (ev.code == KeyCode::CHAR && c == 'h') {
                    for (int i = 0; i < Cc1101Radio::kBins; ++i) s_max_rssi[i] = -115;
                    s_ook_hist_cnt = 0;
                }
            } else if (mode == AppMode::NFC) {
                if (ev.code == KeyCode::CHAR && c == 'h') {
                    s_nfc_hist_cnt = 0;
                } else if (ev.code == KeyCode::CHAR && c == ' ') {
                    last_nfc_poll_ms = 0;  // trigger immediate scan
                }
            }
        }

        // Mode-specific work & rendering
        spr.fillScreen(TFT_BLACK);
        drawTopBar(spr, mode, sound_on);

        if (mode == AppMode::RADAR) {
            static RadarSnapshot snap;
            radar.getSnapshot(snap);
            if (snap.count > 0) {
                if (sel_ac < 0) sel_ac = snap.count - 1;
                if (sel_ac >= snap.count) sel_ac = 0;
            } else {
                sel_ac = 0;
            }
            sweep_deg += 8.0f;
            if (sweep_deg >= 360.0f) sweep_deg -= 360.0f;
            drawRadarMode(spr, snap, sel_ac, sweep_deg);
            spr.pushSprite(0, 0);
            vTaskDelay(pdMS_TO_TICKS(55));
        } else if (mode == AppMode::RF) {
            if (!rf_ook_mode) {
                radio.sweepSpectrum(s_cur_rssi, peak_mhz, peak_dbm);
                for (int i = 0; i < Cc1101Radio::kBins; ++i) {
                    if (s_cur_rssi[i] > s_max_rssi[i]) s_max_rssi[i] = s_cur_rssi[i];
                    s_wf[s_wf_head][i] = s_cur_rssi[i];
                }
                s_wf_head = (s_wf_head + 1) % kWfRows;

                if (sound_on && peak_dbm > -78 && (now_ms - last_geiger_ms) > 110) {
                    int freq_hz = 700 + (peak_dbm + 85) * 35;
                    if (freq_hz < 600) freq_hz = 600;
                    if (freq_hz > 3200) freq_hz = 3200;
                    M5.Speaker.tone(freq_hz, 12);
                    last_geiger_ms = now_ms;
                }
                drawRfSpectrumMode(spr, radio, peak_mhz, peak_dbm);
                spr.pushSprite(0, 0);
                vTaskDelay(pdMS_TO_TICKS(15));
            } else {
                OokCapture cap;
                if (radio.pollOokSniffer(cap, ook_rssi)) {
                    // Push into history (dedup immediate duplicate EV1527 within 800ms)
                    bool dup = (s_ook_hist_cnt > 0 && cap.is_ev1527 && s_ook_hist[0].is_ev1527 &&
                                cap.code == s_ook_hist[0].code &&
                                (cap.timestamp_ms - s_ook_hist[0].timestamp_ms) < 800);
                    if (!dup) {
                        for (int k = 2; k > 0; --k) s_ook_hist[k] = s_ook_hist[k - 1];
                        s_ook_hist[0] = cap;
                        if (s_ook_hist_cnt < 3) s_ook_hist_cnt++;
                        if (sound_on || cap.is_ev1527) {
                            M5.Speaker.tone(cap.is_ev1527 ? 2600 : 1400, 22);
                        }
                    }
                }
                drawRfOokMode(spr, radio, ook_rssi);
                spr.pushSprite(0, 0);
                vTaskDelay(pdMS_TO_TICKS(45));
            }
        } else {
            // NFC Mode
            if (nfc.isReady() && (now_ms - last_nfc_poll_ms >= 350)) {
                last_nfc_poll_ms = now_ms;
                NfcTagInfo tag;
                if (nfc.pollTag(tag)) {
                    bool same_recent = (s_nfc_hist_cnt > 0 &&
                                        std::strcmp(s_nfc_hist[0].uid_str, tag.uid_str) == 0 &&
                                        (tag.timestamp_ms - s_nfc_hist[0].timestamp_ms) < 2500);
                    if (!same_recent) {
                        for (int k = 3; k > 0; --k) s_nfc_hist[k] = s_nfc_hist[k - 1];
                        s_nfc_hist[0] = tag;
                        if (s_nfc_hist_cnt < 4) s_nfc_hist_cnt++;
                        M5.Speaker.tone(2800, 35);
                        ESP_LOGI(TAG, "NFC Tag: UID=%s TYPE=%s ATQA=%02X%02X SAK=%02X NDEF=%s",
                                 tag.uid_str, tag.type_name, tag.atqa[0], tag.atqa[1], tag.sak,
                                 tag.ndef_text);
                    } else {
                        s_nfc_hist[0].timestamp_ms = tag.timestamp_ms;
                    }
                }
            }
            drawNfcMode(spr, nfc, frame_cnt);
            spr.pushSprite(0, 0);
            vTaskDelay(pdMS_TO_TICKS(60));
        }
    }
}

// SPDX-License-Identifier: GPL-3.0-or-later
// QEMU simulation hooks for the Meshtastic Cardputer ADV build (sim build only).
//  * ST7789 window/pixel stream -> QEMU virtual RGB panel (esp_rgb, 0x21000000).
//  * Host key mailbox (written over QEMU's GDB stub) -> InputBroker key events,
//    a stand-in for the TCA8418 keyboard that QEMU does not model.
#include "configuration.h"
#include "input/InputBroker.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <soc/syscon_reg.h>
#include <esp_debug_helpers.h>
#include <esp_log.h>
#include <string.h>

namespace
{
constexpr uint32_t kQemuOrigin = 0x51454d55; // "QEMU" before SYSCON_DATE_REG
constexpr int kWidth = TFT_WIDTH, kHeight = TFT_HEIGHT;

struct RgbDev {
    volatile uint32_t version, size, update_from, update_to;
    volatile const void *update_content;
    volatile uint32_t update_st, bpp;
};
RgbDev *const dev = reinterpret_cast<RgbDev *>(0x21000000);
uint32_t *const fb = reinterpret_cast<uint32_t *>(0x20000000);

bool inQemu() { return REG_READ(SYSCON_DATE_REG - 4) == kQemuOrigin; }

bool ready;
uint16_t winX, winY, winW, winH, row;

// Pixels are written straight into the panel's framebuffer; request a full-frame
// refresh without waiting. QEMU applies it on its next display update (with
// `-display none` that is the QMP screendump), so the guest never blocks.
void flush()
{
    dev->update_from = 0;
    dev->update_to = (uint32_t)kWidth << 16 | kHeight;
    dev->update_content = fb;
    dev->update_st = 1;
}
} // namespace

extern "C" void meshtastic_qemu_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    if (!ready) {
        if (!inQemu())
            return;
        dev->size = (uint32_t)kWidth << 16 | kHeight;
        dev->bpp = 32;
        memset(fb, 0, sizeof(uint32_t) * kWidth * kHeight);
        ready = true;
    }
    winX = x, winY = y, winW = w, winH = h, row = 0;
}

extern "C" void meshtastic_qemu_pixels(const uint16_t *be565, uint32_t count)
{
    if (!ready || row >= winH)
        return;
    uint16_t y = winY + row;
    for (uint32_t i = 0; i < count && i < winW; ++i) {
        uint16_t c = (uint16_t)(be565[i] >> 8 | be565[i] << 8); // panel byte order
        uint32_t r = (c >> 11) & 0x1f, g = (c >> 5) & 0x3f, b = c & 0x1f;
        if (winX + i < kWidth && y < kHeight)
            fb[y * kWidth + winX + i] = (r * 255 / 31) << 16 | (g * 255 / 63) << 8 | (b * 255 / 31);
    }
    if (++row == winH)
        flush();
}

namespace
{
void sendKey(input_broker_event ev, unsigned char ch)
{
    if (!inputBroker)
        return;
    InputEvent e = {};
    e.source = "qemuKB";
    e.inputEvent = ev;
    e.kbchar = ch;
    inputBroker->queueInputEvent(&e);
}

void handleKey(uint8_t c, const uint8_t *next, size_t remaining, size_t &consumed)
{
    consumed = 1;
    if (c == '!') { // simulation debugging aid: dump every task's backtrace
        esp_backtrace_print_all_tasks(24);
    } else if (c == 0x1b && remaining >= 2 && next[0] == '[') { // ESC [ A/B/C/D arrows
        consumed = 3;
        switch (next[1]) {
        case 'A': sendKey(INPUT_BROKER_UP, 0); break;
        case 'B': sendKey(INPUT_BROKER_DOWN, 0); break;
        case 'C': sendKey(INPUT_BROKER_RIGHT, 0); break;
        case 'D': sendKey(INPUT_BROKER_LEFT, 0); break;
        }
    } else if (c == 0x1b) {
        sendKey(INPUT_BROKER_CANCEL, 0);
    } else if (c == '\r' || c == '\n') {
        sendKey(INPUT_BROKER_SELECT, 0);
    } else if (c == 0x7f || c == 0x08) {
        sendKey(INPUT_BROKER_BACK, 0x08);
    } else if (c == '\t') {
        sendKey(INPUT_BROKER_ANYKEY, INPUT_BROKER_MSG_TAB);
    } else if (c >= 0x20 && c < 0x7f) {
        sendKey(INPUT_BROKER_ANYKEY, c);
    }
}
} // namespace

// Key mailbox written by the host through QEMU's GDB stub (see simulate.py):
// fill data[], then set len; the firmware consumes it and clears len.
struct MeshtasticQemuKeys {
    volatile uint32_t len;
    volatile uint8_t data[60];
};
extern "C" {
MeshtasticQemuKeys meshtastic_qemu_keys;
}

namespace
{
void keyTask(void *)
{
    ESP_LOGI("qemu_sim", "key mailbox ready (arrows, Enter, Esc, Tab, text; '!' dumps task backtraces)");
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(20));
        uint32_t len = meshtastic_qemu_keys.len;
        if (!len)
            continue;
        if (len > sizeof(meshtastic_qemu_keys.data))
            len = sizeof(meshtastic_qemu_keys.data);
        uint8_t buf[sizeof(meshtastic_qemu_keys.data)];
        for (uint32_t i = 0; i < len; ++i)
            buf[i] = meshtastic_qemu_keys.data[i];
        meshtastic_qemu_keys.len = 0;
        for (size_t i = 0, used = 0; i < len; i += used) {
            handleKey(buf[i], buf + i + 1, len - i - 1, used);
            vTaskDelay(pdMS_TO_TICKS(300)); // let the UI animate between keys
        }
    }
}

// Created before the scheduler starts so keys and '!' work during setup().
struct KeyboardStarter {
    KeyboardStarter()
    {
        if (inQemu()) {
            xTaskCreate(keyTask, "qemu_kb", 4096, nullptr, 2, nullptr);
#ifdef MESHTASTIC_QEMU_DUMP_AFTER_MS
            xTaskCreate(
                [](void *) {
                    vTaskDelay(pdMS_TO_TICKS(MESHTASTIC_QEMU_DUMP_AFTER_MS));
                    esp_backtrace_print_all_tasks(24);
                    vTaskDelete(nullptr);
                },
                "qemu_dump", 4096, nullptr, 20, nullptr);
#endif
        }
    }
} keyboardStarter;
} // namespace

// QEMU has no SAR ADC model: skip the hardware self-calibration that would hang.
extern "C" void __wrap_adc_calc_hw_calibration_code(int adc_n, int atten)
{
    (void)adc_n;
    (void)atten;
}

// QEMU has no RMT model: report the NeoPixel frame as sent instead of blocking.
extern "C" bool __wrap_rmtWrite(int pin, void *data, size_t num_rmt_symbols, uint32_t timeout_ms)
{
    (void)pin;
    (void)data;
    (void)num_rmt_symbols;
    (void)timeout_ms;
    return true;
}

// QEMU has no I2S model, so the DMA never drains and playTonesRTTTL() (key-press
// beep, called synchronously from the main loop) would spin forever. Accept and
// discard the samples so the tone completes immediately.
extern "C" int __wrap_i2s_write(int port, const void *src, size_t size, size_t *bytes_written, uint32_t ticks)
{
    (void)port;
    (void)src;
    (void)ticks;
    if (bytes_written)
        *bytes_written = size;
    return 0; // ESP_OK
}

// QEMU leaves every GPIO input low. The Cardputer G0 user button is active-low,
// so OneButton would see it held forever; report it released. Other pins keep
// Arduino's implementation (digitalRead is a weak alias of __digitalRead).
extern "C" int __digitalRead(uint8_t pin);
extern "C" int digitalRead(uint8_t pin)
{
    return pin == BUTTON_PIN ? HIGH : __digitalRead(pin);
}

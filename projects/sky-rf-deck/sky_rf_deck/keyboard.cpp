#include "keyboard.h"
#include <M5Unified.h>
#include "esp_log.h"

static const char* TAG = "kbd";

namespace {
constexpr uint8_t TCA8418_ADDR = 0x34;
constexpr uint32_t TCA8418_FREQ = 400000;

constexpr uint8_t REG_CFG = 0x01;
constexpr uint8_t REG_INT_STAT = 0x02;
constexpr uint8_t REG_KEY_LCK_EC = 0x03;
constexpr uint8_t REG_KEY_EVENT_A = 0x04;
constexpr uint8_t REG_KP_GPIO_1 = 0x1D;
constexpr uint8_t REG_KP_GPIO_2 = 0x1E;
constexpr uint8_t REG_KP_GPIO_3 = 0x1F;
constexpr uint8_t REG_GPI_EM_1 = 0x20;
constexpr uint8_t REG_GPI_EM_2 = 0x21;
constexpr uint8_t REG_GPI_EM_3 = 0x22;
constexpr uint8_t REG_GPIO_DIR_1 = 0x23;
constexpr uint8_t REG_GPIO_DIR_2 = 0x24;
constexpr uint8_t REG_GPIO_DIR_3 = 0x25;
constexpr uint8_t REG_GPIO_INT_LVL_1 = 0x26;
constexpr uint8_t REG_GPIO_INT_LVL_2 = 0x27;
constexpr uint8_t REG_GPIO_INT_LVL_3 = 0x28;
constexpr uint8_t REG_GPIO_INT_EN_1 = 0x1A;
constexpr uint8_t REG_GPIO_INT_EN_2 = 0x1B;
constexpr uint8_t REG_GPIO_INT_EN_3 = 0x1C;

constexpr char K_NONE = 0x00;
constexpr char K_TAB = 0x09;
constexpr char K_ENTER = 0x0D;
constexpr char K_BS = 0x08;
constexpr char K_ESC = 0x1B;
constexpr char K_FN = 0x01;
constexpr char K_SHIFT = 0x02;
constexpr char K_CTRL = 0x03;
constexpr char K_OPT = 0x04;
constexpr char K_ALT = 0x05;

struct KeyMapEntry {
    char normal;
    char shifted;
};

constexpr KeyMapEntry kKeyMap[4][14] = {
    { {'`', '~'}, {'1', '!'}, {'2', '@'}, {'3', '#'}, {'4', '$'}, {'5', '%'}, {'6', '^'},
      {'7', '&'}, {'8', '*'}, {'9', '('}, {'0', ')'}, {'-', '_'}, {'=', '+'}, {K_BS, K_BS} },
    { {K_TAB, K_TAB}, {'q', 'Q'}, {'w', 'W'}, {'e', 'E'}, {'r', 'R'}, {'t', 'T'}, {'y', 'Y'},
      {'u', 'U'}, {'i', 'I'}, {'o', 'O'}, {'p', 'P'}, {'[', '{'}, {']', '}'}, {'\\', '|'} },
    { {K_FN, K_FN}, {K_SHIFT, K_SHIFT}, {'a', 'A'}, {'s', 'S'}, {'d', 'D'}, {'f', 'F'}, {'g', 'G'},
      {'h', 'H'}, {'j', 'J'}, {'k', 'K'}, {'l', 'L'}, {';', ':'}, {'\'', '"'}, {K_ENTER, K_ENTER} },
    { {K_CTRL, K_CTRL}, {K_OPT, K_OPT}, {K_ALT, K_ALT}, {'z', 'Z'}, {'x', 'X'}, {'c', 'C'}, {'v', 'V'},
      {'b', 'B'}, {'n', 'N'}, {'m', 'M'}, {',', '<'}, {'.', '>'}, {'/', '?'}, {' ', ' '} }
};
}  // namespace

bool CardputerKeyboard::writeReg(uint8_t reg, uint8_t val) {
    return M5.In_I2C.writeRegister8(TCA8418_ADDR, reg, val, TCA8418_FREQ);
}

bool CardputerKeyboard::readReg(uint8_t reg, uint8_t& val) {
    val = M5.In_I2C.readRegister8(TCA8418_ADDR, reg, TCA8418_FREQ);
    return true;
}

bool CardputerKeyboard::begin() {
    if (!M5.In_I2C.scanID(TCA8418_ADDR, TCA8418_FREQ)) {
        ESP_LOGW(TAG, "TCA8418 not found at 0x%02X", TCA8418_ADDR);
        ready_ = false;
        return false;
    }

    // Configure 7x8 keypad matrix (Cardputer-Adv layout)
    writeReg(REG_GPIO_DIR_1, 0x00);
    writeReg(REG_GPIO_DIR_2, 0x00);
    writeReg(REG_GPIO_DIR_3, 0x00);
    writeReg(REG_GPI_EM_1, 0xFF);
    writeReg(REG_GPI_EM_2, 0xFF);
    writeReg(REG_GPI_EM_3, 0xFF);
    writeReg(REG_GPIO_INT_LVL_1, 0x00);
    writeReg(REG_GPIO_INT_LVL_2, 0x00);
    writeReg(REG_GPIO_INT_LVL_3, 0x00);
    writeReg(REG_GPIO_INT_EN_1, 0xFF);
    writeReg(REG_GPIO_INT_EN_2, 0xFF);
    writeReg(REG_GPIO_INT_EN_3, 0xFF);

    writeReg(REG_KP_GPIO_1, 0x7F);  // 7 rows
    writeReg(REG_KP_GPIO_2, 0xFF);  // 8 cols
    writeReg(REG_KP_GPIO_3, 0x00);

    // Flush FIFO
    for (int i = 0; i < 16; ++i) {
        uint8_t ev = 0;
        readReg(REG_KEY_EVENT_A, ev);
        if (ev == 0) break;
    }
    writeReg(REG_INT_STAT, 0x1F);
    writeReg(REG_CFG, 0x01);  // KE_IEN

    ready_ = true;
    ESP_LOGI(TAG, "TCA8418 initialized (7x8 matrix)");
    return true;
}

bool CardputerKeyboard::poll(KeyEvent& out) {
    out = {};
    if (!ready_) return false;

    uint8_t ec = 0;
    readReg(REG_KEY_LCK_EC, ec);
    uint8_t count = ec & 0x0F;
    while (count > 0) {
        uint8_t ev = 0;
        readReg(REG_KEY_EVENT_A, ev);
        count--;
        if (ev == 0) continue;

        bool pressed = (ev & 0x80) != 0;
        uint8_t code = (ev & 0x7F);
        if (code == 0) continue;
        code -= 1;

        uint8_t raw_row = code / 10;
        uint8_t raw_col = code % 10;

        // Exact M5Cardputer-Adv TCA8418 remap
        uint8_t col = raw_row * 2 + (raw_col > 3 ? 1 : 0);
        uint8_t row = (raw_col + 4) % 4;

        if (row >= 4 || col >= 14) continue;
        char base = kKeyMap[row][col].normal;

        if (base == K_FN) {
            fn_held_ = pressed;
            continue;
        }
        if (base == K_SHIFT) {
            shift_held_ = pressed;
            continue;
        }
        if (!pressed) continue;

        if (base == K_CTRL || base == K_OPT || base == K_ALT || base == K_NONE) continue;

        out.fn = fn_held_;
        out.shift = shift_held_;

        if (base == K_TAB) {
            out.code = KeyCode::TAB;
            writeReg(REG_INT_STAT, 0x1F);
            return true;
        }
        if (base == K_ENTER) {
            out.code = KeyCode::ENTER;
            writeReg(REG_INT_STAT, 0x1F);
            return true;
        }
        if (base == K_BS) {
            out.code = KeyCode::BACKSPACE;
            writeReg(REG_INT_STAT, 0x1F);
            return true;
        }
        if (base == '`' && fn_held_) {
            out.code = KeyCode::ESC;
            writeReg(REG_INT_STAT, 0x1F);
            return true;
        }
        // Arrow keys (work both with Fn and directly on Cardputer arrow cluster)
        if (base == ';') {
            out.code = KeyCode::UP;
            out.ch = ';';
            writeReg(REG_INT_STAT, 0x1F);
            return true;
        }
        if (base == '.') {
            out.code = KeyCode::DOWN;
            out.ch = '.';
            writeReg(REG_INT_STAT, 0x1F);
            return true;
        }
        if (base == ',') {
            out.code = KeyCode::LEFT;
            out.ch = ',';
            writeReg(REG_INT_STAT, 0x1F);
            return true;
        }
        if (base == '/') {
            out.code = KeyCode::RIGHT;
            out.ch = '/';
            writeReg(REG_INT_STAT, 0x1F);
            return true;
        }

        out.code = KeyCode::CHAR;
        out.ch = shift_held_ ? kKeyMap[row][col].shifted : base;
        writeReg(REG_INT_STAT, 0x1F);
        return true;
    }

    writeReg(REG_INT_STAT, 0x1F);
    return false;
}

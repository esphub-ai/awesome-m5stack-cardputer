#pragma once

#include <cstdint>

enum class KeyCode : uint8_t {
    NONE = 0,
    CHAR,
    TAB,
    ENTER,
    BACKSPACE,
    ESC,
    UP,
    DOWN,
    LEFT,
    RIGHT,
};

struct KeyEvent {
    KeyCode code = KeyCode::NONE;
    char ch = 0;
    bool fn = false;
    bool shift = false;
};

class CardputerKeyboard {
public:
    bool begin();
    // Polls TCA8418 event FIFO and returns true if a key-down event was popped.
    bool poll(KeyEvent& out);
    bool isReady() const { return ready_; }

private:
    bool writeReg(uint8_t reg, uint8_t val);
    bool readReg(uint8_t reg, uint8_t& val);

    bool ready_ = false;
    bool fn_held_ = false;
    bool shift_held_ = false;
};

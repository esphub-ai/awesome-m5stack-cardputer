// SPDX-License-Identifier: MIT
// Host-only stand-in for <M5Cardputer.h>: upstream TerminalUi draws into an
// in-memory M5GFX sprite instead of the Cardputer ADV LCD.
#pragma once
#include <lgfx/v1/platforms/device.hpp>
#include <lgfx/v1/platforms/common.hpp>
#include <lgfx/v1/LGFXBase.hpp>
#include <lgfx/v1/LGFX_Sprite.hpp>
#include <cstdint>
#include <cstdio>

using M5Canvas = lgfx::LGFX_Sprite;

// 240x135 landscape "panel" (the device applies setRotation(1) to its 135x240 LCD).
class PreviewDisplay : public lgfx::LGFX_Sprite {
 public:
  void setRotation(std::uint_fast8_t) {}
  void setBrightness(std::uint8_t) {}
};

struct PreviewCardputer {
  PreviewDisplay Display;
};
extern PreviewCardputer M5Cardputer;

struct PreviewSerial {
  void println(const char* text) { std::puts(text); }
};
extern PreviewSerial Serial;

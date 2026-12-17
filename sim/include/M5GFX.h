#pragma once
#define __M5GFX_H__  // the real M5GFX.h becomes a no-op; this header is force-included (-include)
// Host-only stand-in for M5GFX.h. The real M5GFX class needs M5GFX.cpp (board
// autodetect, SDL or hardware), which the sim build excludes. This keeps the
// library's software renderer (sprites, fonts, PNG encoder) and replaces the
// panel with an in-memory sprite, so Display::begin() and push() land in a
// framebuffer that sim/main.cpp writes out as PNG.
#include "lgfx/v1/gitTagVersion.h"
#include "lgfx/v1/platforms/device.hpp"
#include "lgfx/v1/platforms/common.hpp"
#include "lgfx/v1/LGFXBase.hpp"
#include "lgfx/v1/LGFX_Sprite.hpp"
#include "lgfx/v1/LGFX_Button.hpp"

namespace m5gfx {
class M5Canvas : public lgfx::LGFX_Sprite {
 public:
  M5Canvas() : LGFX_Sprite() {}
  M5Canvas(LovyanGFX* parent) : LGFX_Sprite(parent) {}
};

// The "panel": a sprite whose size and depth sim/main.cpp chooses. Rotation is a
// no-op because the display code is written for the landscape orientation.
class M5GFX : public lgfx::LGFX_Sprite {
 public:
  void setRotation(uint_fast8_t) {}
  void setBrightness(uint8_t) {}
};
}  // namespace m5gfx

using M5GFX = m5gfx::M5GFX;
using M5Canvas = m5gfx::M5Canvas;

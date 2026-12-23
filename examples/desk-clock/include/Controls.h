#pragma once
// What a gesture on a button does. Pure, host-tested (test/test_clock_controls).
//   one button (or touch pad)   tap = next, double tap = previous, hold = action
//   two buttons                 button 0 = next, button 1 = previous, hold either = action
#include <stdint.h>

#include "Gesture.h"

namespace controls {

enum class Command : uint8_t { None, Next, Previous, Action };

constexpr uint8_t kMaxButtons = 2;

// Buttons the clock listens to on a board with `physical` of them.
constexpr uint8_t used(uint8_t physical) { return physical < kMaxButtons ? physical : kMaxButtons; }

// Only a lone button needs double taps. Without them a tap acts as soon as it is released.
constexpr bool wantsDouble(uint8_t buttons) { return buttons < 2; }

inline Command commandFor(uint8_t button, GestureEvent ev) {
  switch (ev) {
    case GestureEvent::SINGLE: return button == 0 ? Command::Next : Command::Previous;
    case GestureEvent::DOUBLE: return Command::Previous;
    case GestureEvent::HOLD: return Command::Action;
    default: return Command::None;
  }
}

}  // namespace controls

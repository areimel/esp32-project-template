#pragma once
#include <stdint.h>

// One capacitive touch pad read as a raw number. Pure and header-only (no Arduino includes) so
// it is host-tested. On the ESP32 touchRead() DROPS when a finger is on the pad, so "pressed"
// means the reading fell well below its idle baseline. The percentages are unverified on
// hardware; tune them per unit if the pad chatters or misses.
//
//   calibrate(raw) x N at boot -> baseline = average of the samples
//   update(raw)                -> true while pressed (called every ~10 ms)
class TouchPad {
 public:
  static constexpr uint8_t kDropPct = 25;  // press: reading < baseline * 75%
  // Release needs reading > baseline * 87.5% (half the drop), so a reading hovering at the
  // press line cannot chatter.

  void calibrate(uint16_t raw) {
    if (samples_ < 255) {  // later samples are ignored so sum_ / samples_ stays an average
      sum_ += raw;
      ++samples_;
    }
    baseline_ = uint16_t(sum_ / samples_);
    last_ = raw;
  }

  bool update(uint16_t raw) {
    last_ = raw;
    if (raw == 0 || baseline_ == 0) return pressed_ = false;  // garbage or never calibrated
    if (!pressed_) {
      if (raw < pressLine()) {
        pressed_ = true;
      } else if (raw > baseline_ + margin()) {
        baseline_ = raw;  // far above idle: the pad was touched while calibrating, re-baseline
      } else if (raw > releaseLine() && (++tick_ & 31) == 0) {
        // Slow drift (about every 0.3 s at 10 ms polls). Readings near the press line are
        // ignored so a finger approaching the pad cannot drag the baseline down.
        const int32_t diff = int32_t(raw) - int32_t(baseline_);
        baseline_ = uint16_t(int32_t(baseline_) + (diff >= 0 ? (diff + 7) / 8 : -((-diff + 7) / 8)));
      }
    } else if (raw > releaseLine()) {
      pressed_ = false;
      if (raw > baseline_ + margin()) baseline_ = raw;  // calibration happened under a finger
    }
    return pressed_;
  }

  bool pressed() const { return pressed_; }
  uint16_t baseline() const { return baseline_; }
  uint16_t lastRaw() const { return last_; }

 private:
  uint32_t pressLine() const { return uint32_t(baseline_) * (100 - kDropPct) / 100; }
  uint32_t releaseLine() const { return uint32_t(baseline_) * (100 - kDropPct / 2) / 100; }
  uint32_t margin() const { return uint32_t(baseline_) * (kDropPct / 2) / 100; }

  uint32_t sum_ = 0;
  uint16_t baseline_ = 0, last_ = 0;
  uint8_t samples_ = 0, tick_ = 0;
  bool pressed_ = false;
};

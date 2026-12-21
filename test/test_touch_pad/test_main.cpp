#include "TouchPad.h"
#include <initializer_list>
#include <unity.h>

void setUp() {}
void tearDown() {}

// Idle baseline 60 -> press below 45, release above 52 (integer maths on 75% / 87.5%).
static TouchPad calibrated(uint16_t idle = 60) {
  TouchPad pad;
  for (int i = 0; i < 16; ++i) pad.calibrate(idle);
  return pad;
}

void test_calibration_averages() {
  TouchPad pad;
  pad.calibrate(58);
  pad.calibrate(62);
  TEST_ASSERT_EQUAL_UINT16(60, pad.baseline());
  TEST_ASSERT_EQUAL_UINT16(62, pad.lastRaw());
  TEST_ASSERT_FALSE(pad.pressed());
}

void test_idle_noise_is_not_a_press() {
  TouchPad pad = calibrated();
  for (uint16_t raw : {60, 58, 62, 57, 61, 59, 63}) TEST_ASSERT_FALSE(pad.update(raw));
}

void test_press_and_release_with_hysteresis() {
  TouchPad pad = calibrated();
  TEST_ASSERT_FALSE(pad.update(46));
  TEST_ASSERT_TRUE(pad.update(44));
  TEST_ASSERT_TRUE(pad.update(50));   // between the lines: stays pressed
  TEST_ASSERT_TRUE(pad.update(52));
  TEST_ASSERT_FALSE(pad.update(53));  // above the release line
  TEST_ASSERT_FALSE(pad.update(46));  // above the press line again: still released
}

void test_no_chatter_near_threshold() {
  TouchPad pad = calibrated();
  int changes = 0;
  bool last = false;
  for (int i = 0; i < 200; ++i) {
    const bool now = pad.update(i % 2 ? 44 : 49);  // straddles the press line, below release
    changes += now != last;
    last = now;
  }
  TEST_ASSERT_EQUAL(1, changes);
}

void test_drift_tracking_while_released() {
  TouchPad pad = calibrated(60);
  for (int i = 0; i < 4000; ++i) pad.update(66);  // idle level creeps up
  TEST_ASSERT_UINT16_WITHIN(1, 66, pad.baseline());
  TEST_ASSERT_FALSE(pad.update(66));
  TEST_ASSERT_TRUE(pad.update(46));   // press line moved up with the baseline (49)
}

void test_baseline_frozen_while_pressed() {
  TouchPad pad = calibrated();
  for (int i = 0; i < 2000; ++i) TEST_ASSERT_TRUE(pad.update(30));
  TEST_ASSERT_EQUAL_UINT16(60, pad.baseline());
}

void test_touched_at_boot_recovers() {
  TouchPad pad = calibrated(30);        // finger on the pad during calibration
  TEST_ASSERT_FALSE(pad.update(30));
  TEST_ASSERT_FALSE(pad.update(60));    // lifted: re-baselined upward, never pressed
  TEST_ASSERT_EQUAL_UINT16(60, pad.baseline());
  TEST_ASSERT_TRUE(pad.update(40));     // a real press now works
}

void test_garbage_readings() {
  TouchPad uncal;
  TEST_ASSERT_FALSE(uncal.update(10));  // never calibrated
  TEST_ASSERT_FALSE(uncal.update(0));
  TouchPad pad = calibrated();
  TEST_ASSERT_FALSE(pad.update(0));
  TEST_ASSERT_FALSE(pad.update(65535));
  TEST_ASSERT_TRUE(pad.update(10));
  TEST_ASSERT_FALSE(pad.update(0));     // a zero read releases rather than sticking
  TouchPad zero = calibrated(0);
  TEST_ASSERT_FALSE(zero.update(5));
  TouchPad many;
  for (int i = 0; i < 1000; ++i) many.calibrate(65535);  // sample counter saturates safely
  TEST_ASSERT_EQUAL_UINT16(65535, many.baseline());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_calibration_averages);
  RUN_TEST(test_idle_noise_is_not_a_press);
  RUN_TEST(test_press_and_release_with_hysteresis);
  RUN_TEST(test_no_chatter_near_threshold);
  RUN_TEST(test_drift_tracking_while_released);
  RUN_TEST(test_baseline_frozen_while_pressed);
  RUN_TEST(test_touched_at_boot_recovers);
  RUN_TEST(test_garbage_readings);
  return UNITY_END();
}

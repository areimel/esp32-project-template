#include "Gesture.h"  // first: PlatformIO finds lib/input through the test's own includes
#include "Controls.h"
#include <unity.h>

using controls::Command;
using controls::commandFor;

void setUp() {}
void tearDown() {}

namespace {
constexpr uint32_t kDebounce = 25, kDouble = 300, kLong = 700;

// Presses button for `heldMs`, then waits `afterMs`; returns the first command and when it came.
Command tap(uint8_t buttons, uint8_t button, uint32_t heldMs, uint32_t afterMs, uint32_t& at) {
  Gesture g(kDebounce, kDouble, kLong);
  g.setAssigned(controls::wantsDouble(buttons), true);
  g.reset(false, 0);
  for (uint32_t t = 1; t <= heldMs + afterMs; ++t) {
    const Command c = commandFor(button, g.update(t <= heldMs, t));
    if (c != Command::None) {
      at = t;
      return c;
    }
  }
  return Command::None;
}
}  // namespace

void test_one_button() {
  TEST_ASSERT_TRUE(commandFor(0, GestureEvent::SINGLE) == Command::Next);
  TEST_ASSERT_TRUE(commandFor(0, GestureEvent::DOUBLE) == Command::Previous);
  TEST_ASSERT_TRUE(commandFor(0, GestureEvent::HOLD) == Command::Action);
  TEST_ASSERT_TRUE(commandFor(0, GestureEvent::NONE) == Command::None);
}

void test_two_buttons() {
  TEST_ASSERT_TRUE(commandFor(0, GestureEvent::SINGLE) == Command::Next);
  TEST_ASSERT_TRUE(commandFor(1, GestureEvent::SINGLE) == Command::Previous);
  TEST_ASSERT_TRUE(commandFor(1, GestureEvent::HOLD) == Command::Action);
}

void test_button_counts() {
  TEST_ASSERT_EQUAL(1, controls::used(1));
  TEST_ASSERT_EQUAL(2, controls::used(2));
  TEST_ASSERT_EQUAL(2, controls::used(3));
  TEST_ASSERT_TRUE(controls::wantsDouble(1));
  TEST_ASSERT_FALSE(controls::wantsDouble(2));
}

void test_two_buttons_act_on_release() {
  uint32_t at = 0;
  TEST_ASSERT_TRUE(tap(2, 1, 100, 1000, at) == Command::Previous);
  TEST_ASSERT_LESS_OR_EQUAL(100 + kDebounce + 2, at);  // no double-tap wait
  TEST_ASSERT_TRUE(tap(1, 0, 100, 1000, at) == Command::Next);
  TEST_ASSERT_GREATER_OR_EQUAL(100 + kDouble, at);     // a lone button waits for a second tap
}

void test_long_press_is_the_action() {
  uint32_t at = 0;
  TEST_ASSERT_TRUE(tap(2, 0, 900, 500, at) == Command::Action);
  TEST_ASSERT_TRUE(tap(2, 1, 900, 500, at) == Command::Action);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_one_button);
  RUN_TEST(test_two_buttons);
  RUN_TEST(test_button_counts);
  RUN_TEST(test_two_buttons_act_on_release);
  RUN_TEST(test_long_press_is_the_action);
  return UNITY_END();
}

#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

#include "../../src/c/settings/clay_settings.h"
static ClaySettings s_settings;
ClaySettings *clay_get_settings() { return &s_settings; }

#include "../../src/c/ui/launch_animation.c"

static Window *s_test_window;

static void update_to(const int elapsed_ms) {
    s_mock_animation_implementation->update(s_animation, elapsed_ms * ANIMATION_NORMALIZED_MAX / DURATION_MS);
}

void setUp(void) {
    memset(&s_settings, 0, sizeof(s_settings));
    s_settings.LowBatteryThreshold = 30;
    s_battery_state = (BatteryChargeState) {100, false, false};
    s_animation = NULL;
    mock_animation_reset();
    s_test_window = window_create();
}

void tearDown(void) {
    launch_animation_deinit();
    window_destroy(s_test_window);
}

void test_values_fill_up(void) {
    launch_animation_init(s_test_window);
    TEST_ASSERT_EQUAL_INT(0, launch_animation_fill(60));

    int last = 0;
    for (int ms = 0; ms <= DURATION_MS; ms += 10) {
        update_to(ms);
        const int filled = launch_animation_fill(60);
        TEST_ASSERT_GREATER_OR_EQUAL_INT(last, filled);
        TEST_ASSERT_LESS_OR_EQUAL_INT(60, filled);
        last = filled;
    }
    TEST_ASSERT_EQUAL_INT(60, last);

    animation_unschedule(s_animation);
    TEST_ASSERT_NULL(s_animation);
    TEST_ASSERT_EQUAL_INT(60, launch_animation_fill(60));
}

void test_waits_until_the_watchface_is_visible(void) {
    launch_animation_init(s_test_window);
    TEST_ASSERT_EQUAL_UINT32(REVEAL_TIMEOUT_MS, s_mock_animation_delay_ms);
    s_mock_focus_handlers.did_focus(true);
    TEST_ASSERT_EQUAL_UINT32(0, s_mock_animation_delay_ms);
    animation_unschedule(s_animation);

    // A notification covers the watchface
    s_mock_focus_handlers.will_focus(false);
    s_mock_focus_handlers.did_focus(false);
    TEST_ASSERT_NULL(s_animation);

    // It is dismissed
    s_mock_focus_handlers.will_focus(true);
    TEST_ASSERT_EQUAL_UINT32(REVEAL_TIMEOUT_MS, s_mock_animation_delay_ms);
    TEST_ASSERT_EQUAL_INT(0, launch_animation_fill(60));
    s_mock_focus_handlers.did_focus(true);
    TEST_ASSERT_EQUAL_UINT32(0, s_mock_animation_delay_ms);
    TEST_ASSERT_NOT_NULL(s_animation);
}

void test_no_animation_with_a_low_battery(void) {
    s_battery_state.charge_percent = 30;
    launch_animation_init(s_test_window);
    TEST_ASSERT_NULL(s_animation);
    TEST_ASSERT_EQUAL_INT(60, launch_animation_fill(60));

    s_battery_state.is_charging = true;
    s_mock_focus_handlers.did_focus(true);
    TEST_ASSERT_NOT_NULL(s_animation);
}

void test_closing_the_watchface_stops_the_animation(void) {
    launch_animation_init(s_test_window);
    launch_animation_deinit();
    TEST_ASSERT_NULL(s_animation);
    TEST_ASSERT_FALSE(s_mock_animation_exists);
    TEST_ASSERT_NULL(s_mock_focus_handlers.did_focus);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_values_fill_up);
    RUN_TEST(test_waits_until_the_watchface_is_visible);
    RUN_TEST(test_no_animation_with_a_low_battery);
    RUN_TEST(test_closing_the_watchface_stops_the_animation);
    return UNITY_END();
}

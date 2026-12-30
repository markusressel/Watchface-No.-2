#include "unity/unity.h"
#include <stdbool.h>
#include <time.h>
#include "pebble/pebble.h"

// Mock dependencies
#include "../../src/c/settings/clay_settings.h"
ClaySettings s_settings;
ClaySettings *clay_get_settings() { return &s_settings; }

static int s_update_date_count = 0;
void update_date() { s_update_date_count++; }

void update_steps_or_heartrate() {}

static int s_update_time_count = 0;
void update_time_layer() { s_update_time_count++; }

static int s_weather_tick_count = 0;
void weather_tick_update() { s_weather_tick_count++; }

static int s_weather_forecast_tick_count = 0;
void weather_forecast_tick_update() { s_weather_forecast_tick_count++; }

static int s_ring_update_count = 0;
void dot_ring_update() { s_ring_update_count++; }

#include "../../src/c/settings/dot_rings.c"
#include "../../src/c/system/tick_listener.c"

void setUp(void) {
    s_shows_seconds = false;
    s_hide_seconds_timer = NULL;
    s_mock_tap_handler = NULL;
    registered = false;
    s_tick_handler = NULL;
    s_tick_units = 0;
    s_update_date_count = 0;
    s_update_time_count = 0;
    s_weather_tick_count = 0;
    s_weather_forecast_tick_count = 0;
    memset(&s_settings, 0, sizeof(ClaySettings));
}

void tearDown(void) {
}

void test_register_tick_listener_minutes(void) {
    s_settings.ShowSeconds = SECONDS_OFF;
    register_tick_listener();

    TEST_ASSERT_TRUE(registered);
    TEST_ASSERT_NOT_NULL(s_tick_handler);
    TEST_ASSERT_EQUAL(MINUTE_UNIT, s_tick_units);
}

void test_register_tick_listener_seconds(void) {
    s_settings.ShowSeconds = SECONDS_ALWAYS;
    register_tick_listener();

    TEST_ASSERT_TRUE(registered);
    TEST_ASSERT_NOT_NULL(s_tick_handler);
    TEST_ASSERT_EQUAL(SECOND_UNIT, s_tick_units);
    TEST_ASSERT_TRUE(tick_listener_shows_seconds());
    TEST_ASSERT_NULL(s_mock_tap_handler);
}

void test_seconds_are_shown_for_a_while_after_a_movement(void) {
    s_settings.ShowSeconds = SECONDS_ON_MOVEMENT;
    register_tick_listener();
    TEST_ASSERT_TRUE(tick_listener_shows_seconds()); // after the launch
    TEST_ASSERT_EQUAL(SECOND_UNIT, s_tick_units);
    TEST_ASSERT_EQUAL_UINT32(SECONDS_DURATION_MS, s_mock_timer_timeout_ms);

    s_update_time_count = 0;
    mock_timer_fire();
    TEST_ASSERT_FALSE(tick_listener_shows_seconds());
    TEST_ASSERT_EQUAL(MINUTE_UNIT, s_tick_units);
    TEST_ASSERT_EQUAL_INT(1, s_update_time_count);

    s_mock_tap_handler(ACCEL_AXIS_X, 1);
    TEST_ASSERT_TRUE(tick_listener_shows_seconds());
    TEST_ASSERT_EQUAL(SECOND_UNIT, s_tick_units);
    TEST_ASSERT_EQUAL_INT(2, s_update_time_count);

    s_mock_tap_handler(ACCEL_AXIS_X, 1); // only extends the time
    TEST_ASSERT_EQUAL_INT(2, s_update_time_count);
    TEST_ASSERT_NOT_NULL(s_hide_seconds_timer);

    unregister_tick_listener();
    TEST_ASSERT_FALSE(tick_listener_shows_seconds());
    TEST_ASSERT_NULL(s_hide_seconds_timer);
    TEST_ASSERT_NULL(s_mock_tap_handler);
}

void test_ring_for_the_seconds(void) {
    register_tick_listener();
    struct tm dummy_time = {0};
    s_ring_update_count = 0;
    s_tick_handler(&dummy_time, MINUTE_UNIT);
    TEST_ASSERT_EQUAL_INT(0, s_ring_update_count);
    unregister_tick_listener();

    s_settings.DotRings[2] = DOT_RING_SECONDS;
    register_tick_listener();
#if defined(PBL_ROUND)
    TEST_ASSERT_TRUE(tick_listener_shows_seconds()); // although they are turned off otherwise
    s_ring_update_count = 0;
    s_tick_handler(&dummy_time, SECOND_UNIT);
    TEST_ASSERT_EQUAL_INT(1, s_ring_update_count);
#else
    TEST_ASSERT_FALSE(tick_listener_shows_seconds());
#endif
    unregister_tick_listener();
}

void test_unregister_tick_listener(void) {
    register_tick_listener();
    TEST_ASSERT_TRUE(registered);

    unregister_tick_listener();
    TEST_ASSERT_FALSE(registered);
    TEST_ASSERT_NULL(s_tick_handler);
}

void test_tick_handler_callback_minute(void) {
    register_tick_listener();

    struct tm dummy_time = {0};
    s_tick_handler(&dummy_time, MINUTE_UNIT);

    TEST_ASSERT_EQUAL_INT(0, s_update_date_count);
    TEST_ASSERT_EQUAL_INT(1, s_update_time_count);
    TEST_ASSERT_EQUAL_INT(1, s_weather_tick_count);
    TEST_ASSERT_EQUAL_INT(1, s_weather_forecast_tick_count);
}

void test_tick_handler_updates_weather_only_when_the_minute_changes(void) {
    s_settings.ShowSeconds = SECONDS_ALWAYS;
    register_tick_listener();

    struct tm dummy_time = {0};
    s_tick_handler(&dummy_time, SECOND_UNIT);
    TEST_ASSERT_EQUAL_INT(1, s_update_time_count);
    TEST_ASSERT_EQUAL_INT(0, s_weather_tick_count);
    TEST_ASSERT_EQUAL_INT(0, s_weather_forecast_tick_count);

    s_tick_handler(&dummy_time, SECOND_UNIT | MINUTE_UNIT);
    TEST_ASSERT_EQUAL_INT(2, s_update_time_count);
    TEST_ASSERT_EQUAL_INT(1, s_weather_tick_count);
    TEST_ASSERT_EQUAL_INT(1, s_weather_forecast_tick_count);
}

void test_tick_handler_callback_day(void) {
    register_tick_listener();

    struct tm dummy_time = {0};
    s_tick_handler(&dummy_time, DAY_UNIT | MINUTE_UNIT);

    TEST_ASSERT_EQUAL_INT(1, s_update_date_count);
    TEST_ASSERT_EQUAL_INT(1, s_update_time_count);
    TEST_ASSERT_EQUAL_INT(1, s_weather_tick_count);
    TEST_ASSERT_EQUAL_INT(1, s_weather_forecast_tick_count);
}

// The system calls the handler right after subscribing, without telling what has changed
void test_first_tick_updates_the_date(void) {
    register_tick_listener();

    struct tm dummy_time = {0};
    s_tick_handler(&dummy_time, 0);
    TEST_ASSERT_EQUAL_INT(1, s_update_date_count);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_register_tick_listener_minutes);
    RUN_TEST(test_register_tick_listener_seconds);
    RUN_TEST(test_seconds_are_shown_for_a_while_after_a_movement);
    RUN_TEST(test_ring_for_the_seconds);
    RUN_TEST(test_unregister_tick_listener);
    RUN_TEST(test_tick_handler_callback_minute);
    RUN_TEST(test_tick_handler_updates_weather_only_when_the_minute_changes);
    RUN_TEST(test_tick_handler_callback_day);
    RUN_TEST(test_first_tick_updates_the_date);
    return UNITY_END();
}
#include "unity/unity.h"
#include <pebble.h>

#include "../../src/c/system/health_listener.h"

#include "../../src/c/settings/clay_settings.h"
#include "../../src/c/settings/widget_id.h"
#include "../../src/c/settings/clay_settings.c"
#include "../../src/c/settings/dot_rings.c"

// Mock dependencies
static int s_displayed_step_count;
static int s_displayed_heartrate;

void update_stepcount() {
    s_displayed_step_count = health_get_step_count();
}

void update_heartrate() {
    s_displayed_heartrate = health_get_heartrate();
}

static int s_displayed_activity_heartrate;
void update_steps_or_heartrate() { s_displayed_activity_heartrate = health_get_activity_heartrate(); }

// The time can be changed
static time_t s_now;
static time_t mock_time(time_t *t) { return s_now; }

static int s_ring_step_count;
void dot_ring_update() { s_ring_step_count = health_get_step_count(); }

#undef EXTERN // health_listener.c defines it itself, before it includes the header
#define time mock_time
#include "../../src/c/system/health_listener.c"
#undef time

void setUp(void) {
    mock_storage_reset();
    s_health_handler = NULL;
    registered = false;
    s_mock_step_count = 0;
    s_mock_heart_rate = 0;
    s_heartrate_bpm = 0;
    s_heartrate_time = 0;
    s_mock_activities = HealthActivityNone;
    s_now = 1000000;
    s_displayed_activity_heartrate = -1;
    s_step_count = 0;
    s_displayed_step_count = -1;
    s_displayed_heartrate = -1;

    // By default, enable a health widget so tests register correctly
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.LayoutRowCount = 1;
    s_settings.RowWidgets[0] = WIDGET_HEARTRATE;
}

void tearDown(void) {
}

void test_register_health_event_listener(void) {
    s_mock_heart_rate = 70;
    s_mock_step_count = 1000;

    register_health_event_listener();

    TEST_ASSERT_NOT_NULL(s_health_handler);
    TEST_ASSERT_TRUE(registered);
    TEST_ASSERT_EQUAL_INT(70, s_heartrate_bpm);
    TEST_ASSERT_EQUAL_INT(1000, s_step_count);
    // The layers already exist at this point, so they need an update
    TEST_ASSERT_EQUAL_INT(70, s_displayed_heartrate);
    TEST_ASSERT_EQUAL_INT(1000, s_displayed_step_count);
}

void test_unregister_health_event_listener(void) {
    register_health_event_listener();
    unregister_health_event_listener();

    TEST_ASSERT_NULL(s_health_handler);
    TEST_ASSERT_FALSE(registered);
}

void test_health_handler_heartrate(void) {
    register_health_event_listener();

    s_mock_heart_rate = 85;
    s_health_handler(HealthEventHeartRateUpdate, NULL);

    TEST_ASSERT_EQUAL_INT(85, s_heartrate_bpm);
}

void test_health_handler_movement(void) {
    register_health_event_listener();

    s_mock_step_count = 5000;
    s_health_handler(HealthEventMovementUpdate, NULL);

    TEST_ASSERT_EQUAL_INT(5000, s_step_count);
    TEST_ASSERT_EQUAL_INT(5000, s_ring_step_count);
}

void test_health_handler_significant_update(void) {
    register_health_event_listener();

    s_mock_heart_rate = 90;
    s_mock_step_count = 6000;
    s_health_handler(HealthEventSignificantUpdate, NULL);

    TEST_ASSERT_EQUAL_INT(90, s_heartrate_bpm);
    TEST_ASSERT_EQUAL_INT(6000, s_step_count);
}

void test_health_restore_from_persistence(void) {
    // 1. Write key to storage
    persist_write_int(PERSIST_KEY_LAST_HEARTRATE, 72);

    // 2. Register (should restore)
    register_health_event_listener();

    TEST_ASSERT_EQUAL_INT(72, s_heartrate_bpm);
}

void test_health_ignore_zero_heartrate_update(void) {
    register_health_event_listener();
    s_heartrate_bpm = 75;

    // 1. Trigger update with 0
    s_mock_heart_rate = 0;
    s_health_handler(HealthEventHeartRateUpdate, NULL);

    // 2. Value should remain 75 (not overwritten by 0)
    TEST_ASSERT_EQUAL_INT(75, s_heartrate_bpm);
}

void test_health_ignore_zero_heartrate_significant(void) {
    register_health_event_listener();
    s_heartrate_bpm = 75;

    // 1. Trigger update with 0
    s_mock_heart_rate = 0;
    s_health_handler(HealthEventSignificantUpdate, NULL);

    // 2. Value should remain 75 (not overwritten by 0)
    TEST_ASSERT_EQUAL_INT(75, s_heartrate_bpm);
}

void test_health_save_to_persistence_on_unregister(void) {
    register_health_event_listener();
    s_heartrate_bpm = 82;

    // Unregister should save to persistence
    unregister_health_event_listener();

    TEST_ASSERT_TRUE(persist_exists(PERSIST_KEY_LAST_HEARTRATE));
    TEST_ASSERT_EQUAL_INT(82, persist_read_int(PERSIST_KEY_LAST_HEARTRATE));
}

void test_health_does_not_save_zero_to_persistence_on_unregister(void) {
    register_health_event_listener();
    s_heartrate_bpm = 0;

    // Unregister should NOT save 0 to persistence
    unregister_health_event_listener();

    TEST_ASSERT_FALSE(persist_exists(PERSIST_KEY_LAST_HEARTRATE));
}

void test_health_listener_not_registered_if_inactive(void) {
    // 1. Configure settings to NOT have active health widgets
    s_settings.LayoutRowCount = 1;
    s_settings.RowWidgets[0] = WIDGET_WEATHER;

    // 2. Register
    register_health_event_listener();

    // 3. Verify it was NOT registered
    TEST_ASSERT_NULL(s_health_handler);
    TEST_ASSERT_FALSE(registered);
}

void test_health_listener_is_registered_for_the_step_goal_ring(void) {
    s_settings.RowWidgets[0] = WIDGET_WEATHER;
    s_settings.DotRings[1] = DOT_RING_STEPS;
    register_health_event_listener();
#if defined(PBL_ROUND)
    TEST_ASSERT_TRUE(registered);
#else
    TEST_ASSERT_FALSE(registered); // there is no ring
#endif
}

void test_health_already_registered(void) {
    register_health_event_listener();
    TEST_ASSERT_TRUE(registered);
    // Call again
    register_health_event_listener();
    TEST_ASSERT_TRUE(registered);
}

void test_health_unregister_not_registered(void) {
    TEST_ASSERT_FALSE(registered);
    unregister_health_event_listener();
    TEST_ASSERT_FALSE(registered);
}

void test_health_subscribe_failure(void) {
    s_mock_health_subscribe_success = false;
    register_health_event_listener();
    const bool registered_after_failure = registered;
    s_mock_health_subscribe_success = true;
    TEST_ASSERT_NULL(s_health_handler);
    TEST_ASSERT_FALSE(registered_after_failure);

    // The next attempt must not be skipped
    register_health_event_listener();
    TEST_ASSERT_NOT_NULL(s_health_handler);
}

void test_health_handler_unhandled_events(void) {
    register_health_event_listener();
    s_health_handler(HealthEventSleepUpdate, NULL);
    s_health_handler(HealthEventMetricAlert, NULL);
    s_health_handler((HealthEventType)999, NULL); // default case
}

void test_health_widget_active_other_rows(void) {
    // Test row 1
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.LayoutRowCount = 2;
    s_settings.RowWidgets[0] = WIDGET_WEATHER;
    s_settings.RowWidgets[1] = WIDGET_STEPCOUNT;
    register_health_event_listener();
    TEST_ASSERT_TRUE(registered);
    unregister_health_event_listener();

    // Test row 2
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.LayoutRowCount = 3;
    s_settings.RowWidgets[2] = WIDGET_HEARTRATE;
    register_health_event_listener();
    TEST_ASSERT_TRUE(registered);
    unregister_health_event_listener();

    // Test row 3
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.LayoutRowCount = 4;
    s_settings.RowWidgets[3] = WIDGET_HEARTRATE;
    register_health_event_listener();
    TEST_ASSERT_TRUE(registered);
    unregister_health_event_listener();

    // Test row 4
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.LayoutRowCount = 5;
    s_settings.RowWidgets[4] = WIDGET_HEARTRATE;
    register_health_event_listener();
    TEST_ASSERT_TRUE(registered);
    unregister_health_event_listener();

    // Test row 5
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.LayoutRowCount = 6;
    s_settings.RowWidgets[5] = WIDGET_HEARTRATE;
    register_health_event_listener();
    TEST_ASSERT_TRUE(registered);
    unregister_health_event_listener();

    // Test row 6
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.LayoutRowCount = 7;
    s_settings.RowWidgets[6] = WIDGET_HEARTRATE;
    register_health_event_listener();
    TEST_ASSERT_TRUE(registered);
    unregister_health_event_listener();

    // Test out-of-bounds row (default case)
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.LayoutRowCount = 8;
    register_health_event_listener();
    TEST_ASSERT_FALSE(registered);
}

void test_activity_heartrate_only_during_an_activity(void) {
    s_settings.RowWidgets[0] = WIDGET_STEPS_OR_HEARTRATE;
    register_health_event_listener();
    TEST_ASSERT_TRUE(registered);

    s_mock_heart_rate = 120;
    s_health_handler(HealthEventHeartRateUpdate, NULL);
    TEST_ASSERT_EQUAL_INT(0, s_displayed_activity_heartrate);

    s_mock_activities = HealthActivitySleep | HealthActivityRestfulSleep;
    TEST_ASSERT_EQUAL_INT(0, health_get_activity_heartrate());

    const HealthActivity activities[] = {HealthActivityWalk, HealthActivityRun, HealthActivityOpenWorkout};
    for (size_t i = 0; i < ARRAY_LENGTH(activities); i++) {
        s_mock_activities = activities[i];
        s_displayed_activity_heartrate = -1;
        s_health_handler(HealthEventMovementUpdate, NULL);
        TEST_ASSERT_EQUAL_INT(120, s_displayed_activity_heartrate);
    }
}

void test_activity_heartrate_needs_a_recent_reading(void) {
    // The restored value may be hours old
    persist_write_int(PERSIST_KEY_LAST_HEARTRATE, 72);
    s_mock_activities = HealthActivityWalk;
    register_health_event_listener();
    TEST_ASSERT_EQUAL_INT(72, health_get_heartrate());
    TEST_ASSERT_EQUAL_INT(0, health_get_activity_heartrate());

    s_mock_heart_rate = 110;
    s_health_handler(HealthEventHeartRateUpdate, NULL);
    TEST_ASSERT_EQUAL_INT(110, health_get_activity_heartrate());
    s_now += 5 * 60;
    TEST_ASSERT_EQUAL_INT(110, health_get_activity_heartrate());
    s_now += 1;
    TEST_ASSERT_EQUAL_INT(0, health_get_activity_heartrate());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_register_health_event_listener);
    RUN_TEST(test_unregister_health_event_listener);
    RUN_TEST(test_health_handler_heartrate);
    RUN_TEST(test_health_handler_movement);
    RUN_TEST(test_health_handler_significant_update);
    RUN_TEST(test_health_restore_from_persistence);
    RUN_TEST(test_health_ignore_zero_heartrate_update);
    RUN_TEST(test_health_ignore_zero_heartrate_significant);
    RUN_TEST(test_health_save_to_persistence_on_unregister);
    RUN_TEST(test_health_does_not_save_zero_to_persistence_on_unregister);
    RUN_TEST(test_health_listener_not_registered_if_inactive);
    RUN_TEST(test_health_already_registered);
    RUN_TEST(test_health_listener_is_registered_for_the_step_goal_ring);
    RUN_TEST(test_health_unregister_not_registered);
    RUN_TEST(test_health_subscribe_failure);
    RUN_TEST(test_health_handler_unhandled_events);
    RUN_TEST(test_health_widget_active_other_rows);
    RUN_TEST(test_activity_heartrate_only_during_an_activity);
    RUN_TEST(test_activity_heartrate_needs_a_recent_reading);
    return UNITY_END();
}
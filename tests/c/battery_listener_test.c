#include "unity/unity.h"
#include <pebble.h>
#include "../../src/c/system/battery_listener.h"

// Mock dependencies
static int s_update_battery_bar_count = 0;

void update_battery_bar() {
    s_update_battery_bar_count++;
}

static int s_update_dot_ring_count = 0;
void dot_ring_update() { s_update_dot_ring_count++; }

#include "../../src/c/system/battery_listener.c"

void setUp(void) {
    s_battery_handler = NULL;
    registered = false;
    s_battery_level = -1;
    s_battery_charging = false;
    s_update_battery_bar_count = 0;
    s_update_dot_ring_count = 0;
}

void tearDown(void) {
}

void test_register_battery_listener(void) {
    register_battery_listener();
    TEST_ASSERT_NOT_NULL(s_battery_handler);
    TEST_ASSERT_TRUE(registered);

    // Register again should ignore
    register_battery_listener();
}

void test_unregister_battery_listener(void) {
    register_battery_listener();
    unregister_battery_listener();
    TEST_ASSERT_NULL(s_battery_handler);
    TEST_ASSERT_FALSE(registered);
}

void test_battery_callback(void) {
    register_battery_listener();

    BatteryChargeState state = {
        .charge_percent = 50,
        .is_charging = true,
        .is_plugged = true
    };

    // Simulate callback
    s_battery_handler(state);

    TEST_ASSERT_EQUAL_INT(50, battery_get_level());
    TEST_ASSERT_EQUAL_INT(1, s_update_dot_ring_count);
    TEST_ASSERT_TRUE(battery_is_charging());
}

void test_force_battery_update(void) {
    register_battery_listener();

    s_battery_state.charge_percent = 75;
    s_battery_state.is_charging = false;

    force_battery_update();

    TEST_ASSERT_EQUAL_INT(75, battery_get_level());
    TEST_ASSERT_FALSE(battery_is_charging());
}

static int updates_after_state(uint8_t percent, bool charging, bool plugged) {
    s_update_battery_bar_count = 0;
    s_battery_handler((BatteryChargeState){
        .charge_percent = percent, .is_charging = charging, .is_plugged = plugged
    });
    return s_update_battery_bar_count;
}

void test_battery_callback_updates_on_charging_change_at_same_level(void) {
    register_battery_listener();
    TEST_ASSERT_EQUAL_INT(1, updates_after_state(50, false, false));

    // Nothing changed
    TEST_ASSERT_EQUAL_INT(0, updates_after_state(50, false, false));
    // Plugged in
    TEST_ASSERT_EQUAL_INT(1, updates_after_state(50, true, true));
    TEST_ASSERT_EQUAL_INT(0, updates_after_state(50, true, true));
    // Unplugged
    TEST_ASSERT_EQUAL_INT(1, updates_after_state(50, false, false));
}

void test_battery_callback_updates_when_charging_finishes(void) {
    register_battery_listener();
    updates_after_state(100, true, true);

    // Fully charged, but still plugged in
    TEST_ASSERT_EQUAL_INT(1, updates_after_state(100, false, true));
    TEST_ASSERT_FALSE(battery_is_charging());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_register_battery_listener);
    RUN_TEST(test_unregister_battery_listener);
    RUN_TEST(test_battery_callback);
    RUN_TEST(test_force_battery_update);
    RUN_TEST(test_battery_callback_updates_on_charging_change_at_same_level);
    RUN_TEST(test_battery_callback_updates_when_charging_finishes);
    return UNITY_END();
}
#include "unity/unity.h"
#include <pebble.h>

static int s_light = -1;
static void mock_light_enable(const bool enable) { s_light = enable; }
#define light_enable mock_light_enable

#include "../../src/c/system/backlight.c"

void setUp(void) {
    backlight_keep_on(false);
    s_light = -1;
}

void tearDown(void) {
}

void test_light_returns_to_normal_on_request(void) {
    backlight_keep_on(true);
    TEST_ASSERT_EQUAL_INT(1, s_light);
    backlight_keep_on(false);
    TEST_ASSERT_EQUAL_INT(0, s_light);
    TEST_ASSERT_EQUAL_INT(0, s_mock_active_timer_count);
}

void test_light_returns_to_normal_without_the_phone(void) {
    backlight_keep_on(true);
    backlight_keep_on(true);
    TEST_ASSERT_EQUAL_INT(1, s_mock_active_timer_count);
    TEST_ASSERT_EQUAL_INT(1, s_light);
    mock_timer_fire();
    TEST_ASSERT_EQUAL_INT(0, s_light);
    TEST_ASSERT_EQUAL_INT(0, s_mock_active_timer_count);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_light_returns_to_normal_on_request);
    RUN_TEST(test_light_returns_to_normal_without_the_phone);
    return UNITY_END();
}

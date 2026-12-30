#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

// Mock dependencies
#include "../../src/c/settings/clay_settings.h"
static ClaySettings s_settings;
ClaySettings *clay_load_settings() { return &s_settings; }
ClaySettings *clay_get_settings() { return &s_settings; }

#include "../../src/c/ui/theme.h"
void apply_theme_from_settings(ClaySettings *settings, Window *window) {}

#include "../../src/c/weather/weather_data.h"
void weather_init_data() {}
static int s_weather_saved_count = 0;
void deinit_weather_data() { s_weather_saved_count++; }

#include "../../src/c/ui/ui_state.h"
void ui_state_init(Window *window) {}
void ui_state_deinit() {}

#include "../../src/c/ui/watch_layout.h"
void build_layout_from_settings(const ClaySettings *settings) {}

#include "../../src/c/app_messaging/app_messaging.h"
void app_messaging_initialize() {}
static int s_app_ready_count = 0;
void app_messaging_send_app_ready() { s_app_ready_count++; }
static int s_settings_request_count = 0;
void app_messaging_send_app_ready_and_request_settings() { s_settings_request_count++; }

#include "../../src/c/ui/window.h"
void window_load(Window *window) {}
void window_unload(Window *window) {}

#include "../../src/c/ui/launch_animation.h"
static int s_launch_animation_starts = 0;
static int s_launch_animation_stops = 0;
void launch_animation_init(Window *window) { s_launch_animation_starts++; }
void launch_animation_deinit() { s_launch_animation_stops++; }

// Avoid collision with real main
#define main main_under_test
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type" // only main() may end without a return, and it is renamed here
#include "../../src/c/system/backlight.c"
#include "../../src/c/main.c"
#pragma GCC diagnostic pop
#undef main

void setUp(void) {
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.InitialSyncDone = true;
    s_weather_saved_count = 0;
    s_app_ready_count = 0;
    s_settings_request_count = 0;
    s_launch_animation_starts = 0;
    s_launch_animation_stops = 0;
}
void tearDown(void) {}

void test_main_init_deinit(void) {
    init();
    deinit();
}

void test_main_lifecycle(void) {
    main_under_test();
    TEST_ASSERT_EQUAL_INT(1, s_app_ready_count);
    TEST_ASSERT_EQUAL_INT(0, s_settings_request_count);
    TEST_ASSERT_EQUAL_INT(1, s_weather_saved_count);
    TEST_ASSERT_EQUAL_INT(1, s_launch_animation_starts);
    TEST_ASSERT_EQUAL_INT(1, s_launch_animation_stops);
}

void test_main_lifecycle_request_settings(void) {
    s_settings.InitialSyncDone = false;
    main_under_test();
    TEST_ASSERT_EQUAL_INT(0, s_app_ready_count);
    TEST_ASSERT_EQUAL_INT(1, s_settings_request_count);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_main_init_deinit);
    RUN_TEST(test_main_lifecycle);
    RUN_TEST(test_main_lifecycle_request_settings);
    return UNITY_END();
}

#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

// Mock dependencies
#include "../../src/c/ui/watch_layout.h"
WatchLayout *watch_layout_get_layout() { return NULL; }

// Order of the calls while reloading the layout
static char s_calls[8];
static void record_call(char call) { s_calls[strlen(s_calls)] = call; }
void build_layout_from_settings(const ClaySettings *settings) { record_call('b'); }

#include "../../src/c/ui/theme.h"
void apply_theme_from_settings(ClaySettings *settings, Window *window) { record_call('t'); }

#include "../../src/c/ui/ui_state.h"
void ui_state_create_layers(WatchLayout *layout) { record_call('c'); }
void ui_state_destroy_layers() { record_call('d'); }

#include "../../src/c/system/tick_listener.h"
static int s_listener_count = 0; // registered and not unregistered
void register_tick_listener() { s_listener_count++; }
void unregister_tick_listener() { s_listener_count--; }

#include "../../src/c/system/battery_listener.h"
void register_battery_listener() { s_listener_count++; }
void unregister_battery_listener() { s_listener_count--; }
void force_battery_update() {}

#include "../../src/c/system/health_listener.h"
void register_health_event_listener() { s_listener_count++; }
void unregister_health_event_listener() { s_listener_count--; }

#include "../../src/c/system/phone_connection.h"
void register_phone_connection_listener() { s_listener_count++; }
void unregister_phone_connection_listener() { s_listener_count--; }
void force_phone_connection_update() {}

#include "../../src/c/ui/layer/status.h"
Layer *status_layer_create(Layer *parent) { return NULL; }
void status_layer_destroy() {}

#include "../../src/c/ui/layer/dot_ring.h"
void dot_ring_create(Layer *parent_layer) {}
void dot_ring_destroy() {}

#include "../../src/c/weather/weather_data.h"
static int s_weather_check_count = 0;
void weather_check_and_request_update() { s_weather_check_count++; }
static bool s_weather_updates_running = false;
void weather_start_updates() { s_weather_updates_running = true; }
void weather_stop_updates() { s_weather_updates_running = false; }

#include "../../src/c/ui/window.c"

void setUp(void) { memset(s_calls, 0, sizeof(s_calls)); }
void tearDown(void) {}

void test_window_load_unload(void) {
    mock_memory_reset();

    // Assert start state
    TEST_ASSERT_EQUAL_INT(0, mock_memory_allocated_bytes());

    Window *window = window_create();
    window_load(window);

    // Assert that we have allocated memory on load
    TEST_ASSERT_TRUE(mock_memory_peak_allocated_bytes() > 0);
    TEST_ASSERT_TRUE(mock_memory_alloc_count() > 0);

    TEST_ASSERT_TRUE(s_weather_updates_running);
    TEST_ASSERT_EQUAL_INT(1, s_weather_check_count);
    TEST_ASSERT_EQUAL_INT(4, s_listener_count);

    window_unload(window);
    TEST_ASSERT_FALSE(s_weather_updates_running);
    TEST_ASSERT_EQUAL_INT(0, s_listener_count);
    window_destroy(window);

    // Assert that everything is cleaned up and there are no memory leaks
    TEST_ASSERT_EQUAL_INT(0, mock_memory_allocated_bytes());
    TEST_ASSERT_EQUAL_INT(0, mock_memory_alloc_count());
}

void test_window_reload_layout_builds_the_layout_between_unload_and_load(void) {
    ClaySettings settings = {0};
    Window *window = window_create();
    window_load(window);
    memset(s_calls, 0, sizeof(s_calls));

    window_reload_layout(&settings, window);
    TEST_ASSERT_EQUAL_STRING("dtbc", s_calls);

    window_unload(window);
    window_destroy(window);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_window_load_unload);
    RUN_TEST(test_window_reload_layout_builds_the_layout_between_unload_and_load);
    return UNITY_END();
}

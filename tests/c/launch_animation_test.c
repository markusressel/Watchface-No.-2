#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

#include "../../src/c/settings/clay_settings.h"
static ClaySettings s_settings;
ClaySettings *clay_get_settings() { return &s_settings; }

#include "../../src/c/ui/theme.h"
static Theme s_theme;
Theme *theme_get_theme() { return &s_theme; }

#include "../../src/c/ui/launch_animation.c"

#define SIZE 32

static Window *s_test_window;

static void update_to(const int elapsed_ms) {
    s_mock_animation_implementation->update(s_animation, elapsed_ms * ANIMATION_NORMALIZED_MAX / DURATION_MS + 1);
}

// Fills the screen with the background
static void clear_screen() {
#if defined(PBL_COLOR)
    memset(s_mock_frame_buffer, s_theme.BackgroundColor.argb, sizeof(s_mock_frame_buffer));
#else
    memset(s_mock_frame_buffer, 0, sizeof(s_mock_frame_buffer));
#endif
}

static bool is_drawn(const int x, const int y) {
#if defined(PBL_COLOR)
    return s_mock_frame_buffer[y][x] != s_theme.BackgroundColor.argb;
#else
    return mock_frame_buffer_get(x, y);
#endif
}

static int count_drawn() {
    int count = 0;
    for (int y = 0; y < SIZE; y++) {
        for (int x = 0; x < SIZE; x++) count += is_drawn(x, y);
    }
    return count;
}

void setUp(void) {
    memset(&s_settings, 0, sizeof(s_settings));
    s_settings.LowBatteryThreshold = 30;
    s_battery_state = (BatteryChargeState) {100, false, false};
    s_theme.BackgroundColor = GColorBlack;
    s_animation = NULL;
    s_mock_frame_corner = 0;
    mock_animation_reset();
    clear_screen();
    s_test_window = window_create();
    launch_animation_init(s_test_window);
}

void tearDown(void) {
    launch_animation_deinit();
    window_destroy(s_test_window);
}

void test_starts_when_the_watchface_is_visible(void) {
    TEST_ASSERT_NULL(s_animation);
    s_mock_focus_handlers.did_focus(false);
    TEST_ASSERT_NULL(s_animation);
    s_mock_focus_handlers.did_focus(true);
    TEST_ASSERT_NOT_NULL(s_animation);
    animation_unschedule(s_animation);
    TEST_ASSERT_NULL(s_animation);
}

void test_no_animation_with_a_low_battery(void) {
    s_battery_state.charge_percent = 30;
    s_mock_focus_handlers.did_focus(true);
    TEST_ASSERT_NULL(s_animation);

    s_battery_state.is_charging = true;
    s_mock_focus_handlers.did_focus(true);
    TEST_ASSERT_NOT_NULL(s_animation);
}

void test_closing_the_watchface_stops_the_animation(void) {
    s_mock_focus_handlers.did_focus(true);
    launch_animation_deinit();
    TEST_ASSERT_NULL(s_animation);
    TEST_ASSERT_FALSE(s_mock_animation_exists);
    TEST_ASSERT_NULL(s_mock_focus_handlers.did_focus);
}

void test_light_runs_along_the_whole_length(void) {
    TEST_ASSERT_EQUAL_INT(0, launch_animation_glow_level(50, 100));
    s_mock_focus_handlers.did_focus(true);
    int last_brightest = -1;
    for (int ms = 0; ms <= DURATION_MS; ms += 10) {
        update_to(ms);
        for (int i = 0; i < 100; i++) {
            if (launch_animation_glow_level(i, 100) < 2) continue;
            TEST_ASSERT_GREATER_OR_EQUAL_INT(last_brightest, i);
            last_brightest = i;
            break;
        }
    }
    TEST_ASSERT_GREATER_THAN_INT(80, last_brightest);
    // Nothing glows at the start and at the end, so that it doesn't flash
    update_to(0);
    for (int i = 0; i < 100; i++) TEST_ASSERT_EQUAL_INT(0, launch_animation_glow_level(i, 100));
    update_to(DURATION_MS);
    for (int i = 0; i < 100; i++) TEST_ASSERT_EQUAL_INT(0, launch_animation_glow_level(i, 100));
}

void test_only_the_pixels_next_to_a_dot_glow(void) {
    s_mock_focus_handlers.did_focus(true);
    update_to(DURATION_MS / 2);
    mock_frame_buffer_set(16, 16);
    launch_animation_draw_glow(NULL, NULL, GRect(10, 10, 12, 12), false);
    TEST_ASSERT_EQUAL_INT(5, count_drawn());
    TEST_ASSERT_TRUE(is_drawn(15, 16) && is_drawn(17, 16) && is_drawn(16, 15) && is_drawn(16, 17));
}

void test_glow_reaches_one_pixel_beyond_the_area(void) {
    s_mock_focus_handlers.did_focus(true);
    update_to(DURATION_MS / 2);
    mock_frame_buffer_set(16, 16);
    launch_animation_draw_glow(NULL, NULL, GRect(16, 16, 1, 1), false);
    TEST_ASSERT_EQUAL_INT(5, count_drawn());
}

void test_nothing_outside_of_the_area_glows(void) {
    s_mock_focus_handlers.did_focus(true);
    update_to(DURATION_MS / 2);
    // On every side of the area, right next to the pixels that its glow can reach
    mock_frame_buffer_set(8, 16);
    mock_frame_buffer_set(9, 14);
    mock_frame_buffer_set(16, 8);
    mock_frame_buffer_set(14, 9);
    mock_frame_buffer_set(23, 16);
    mock_frame_buffer_set(16, 23);
    launch_animation_draw_glow(NULL, NULL, GRect(10, 10, 12, 12), false);
    TEST_ASSERT_EQUAL_INT(6, count_drawn());
}

void test_glow_at_the_edges_of_a_round_screen(void) {
    s_mock_frame_corner = 8;
    s_mock_focus_handlers.did_focus(true);
    for (int ms = 0; ms <= DURATION_MS; ms += 50) {
        update_to(ms);
        clear_screen();
        mock_frame_buffer_set(3, 1);
        launch_animation_draw_glow(NULL, NULL, GRect(0, 0, SIZE, SIZE), false);
        TEST_ASSERT_FALSE(is_drawn(3, 0)); // not on the screen
        launch_animation_draw_glow(NULL, NULL, GRect(-3, -3, SIZE + 6, SIZE + 6), false);
    }
}

void test_light_starts_at_the_side_where_the_level_starts(void) {
    s_mock_focus_handlers.did_focus(true);
    for (int to_left = 0; to_left < 2; to_left++) {
        update_to(DURATION_MS / 4);
        clear_screen();
        mock_frame_buffer_set(1, 16);
        mock_frame_buffer_set(30, 16);
        launch_animation_draw_glow(NULL, NULL, GRect(0, 0, SIZE, SIZE), to_left);
        TEST_ASSERT_EQUAL_INT(!to_left, is_drawn(2, 16));
        TEST_ASSERT_EQUAL_INT(to_left, is_drawn(29, 16));
    }
}

void test_nothing_is_drawn_without_the_animation(void) {
    mock_frame_buffer_set(16, 16);
    launch_animation_draw_glow(NULL, NULL, GRect(0, 0, SIZE, SIZE), false);
    TEST_ASSERT_EQUAL_INT(1, count_drawn());
}

#if defined(PBL_COLOR)
void test_glow_is_between_the_color_and_the_background(void) {
    TEST_ASSERT_EQUAL_HEX8(0b11101010, launch_animation_glow_color(GColorWhite, 2).argb);
    TEST_ASSERT_EQUAL_HEX8(0b11010101, launch_animation_glow_color(GColorWhite, 1).argb);
    s_theme.BackgroundColor = GColorWhite;
    TEST_ASSERT_EQUAL_HEX8(0b11010101, launch_animation_glow_color(GColorBlack, 2).argb);
}
#endif

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_starts_when_the_watchface_is_visible);
    RUN_TEST(test_no_animation_with_a_low_battery);
    RUN_TEST(test_closing_the_watchface_stops_the_animation);
    RUN_TEST(test_light_runs_along_the_whole_length);
    RUN_TEST(test_only_the_pixels_next_to_a_dot_glow);
    RUN_TEST(test_glow_reaches_one_pixel_beyond_the_area);
    RUN_TEST(test_nothing_outside_of_the_area_glows);
    RUN_TEST(test_glow_at_the_edges_of_a_round_screen);
    RUN_TEST(test_light_starts_at_the_side_where_the_level_starts);
    RUN_TEST(test_nothing_is_drawn_without_the_animation);
#if defined(PBL_COLOR)
    RUN_TEST(test_glow_is_between_the_color_and_the_background);
#endif
    return UNITY_END();
}

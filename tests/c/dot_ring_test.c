#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

#include "../../src/c/ui/theme.h"
#include "../../src/c/ui/layer_factory.h"

static Theme s_theme;
Theme *theme_get_theme() { return &s_theme; }

static int s_level = 100;
int battery_get_level() { return s_level; }
static int s_steps = 0;
int health_get_step_count() { return s_steps; }

static int s_layer_count = 0;
Layer *layer_factory_create_custom_layer(LayerBuilder builder, LayerUpdateProc update_proc) {
    s_layer_count++;
    return layer_create(builder.bounds);
}
LayerBuilder layer_builder_from_rect(Layer *parent, GRect bounds) {
    return (LayerBuilder){.parent = parent, .bounds = bounds};
}

#if defined(PBL_ROUND)
#include "round_mock.h"
#endif

#include "../../src/c/settings/clay_settings.c"
#include "../../src/c/settings/dot_rings.c"
#include "../../src/c/ui/graphics/rim.c"

static bool s_shows_seconds = false;
bool tick_listener_shows_seconds() { return s_shows_seconds; }
#if defined(PBL_ROUND)
static time_t mock_time(time_t *t) { return 1798483533; } // 33 seconds after a full minute
#define time mock_time
#endif
#include "launch_animation_mock.h"
#include "../../src/c/ui/layer/dot_ring.c"
#undef time

void setUp(void) {
    clay_reset_to_default_settings(clay_get_settings());
    s_theme.BatteryFillColor = GColorGreen;
    s_theme.BatteryLowColor = GColorRed;
    s_theme.StepcountTextColor = GColorBlue;
    s_layer_count = 0;
    s_level = 100;
    s_steps = 0;
}

void tearDown(void) {}

#if defined(PBL_ROUND)

// Draws the ring, checks that it has 60 dots of the color, and returns how many are lit
static int count_lit_dots(const GColor color) {
    reset_graphics_fill_rect_calls();
    ring_update_proc((Layer *) 1, NULL);
    TEST_ASSERT_EQUAL_INT(60, get_graphics_fill_rect_call_count());
    int lit = 0;
    for (int i = 0; i < 60; i++) {
        const GraphicsFillRectCall *call = &get_graphics_fill_rect_calls()[i];
        TEST_ASSERT_TRUE(gcolor_equal(color, call->fill_color));
        if (call->rect.size.w == 3) {
            TEST_ASSERT_EQUAL_INT_MESSAGE(i, lit, "the lit dots have to be at the start");
            lit++;
        } else {
            TEST_ASSERT_EQUAL_INT(1, call->rect.size.w);
        }
    }
    return lit;
}

void test_ring_shows_the_battery(void) {
    TEST_ASSERT_EQUAL_INT(60, count_lit_dots(GColorGreen));
    s_level = 50;
    TEST_ASSERT_EQUAL_INT(30, count_lit_dots(GColorGreen));
    s_level = 30; // the default threshold
    TEST_ASSERT_EQUAL_INT(18, count_lit_dots(GColorRed));
    s_level = 1;
    TEST_ASSERT_EQUAL_INT(1, count_lit_dots(GColorRed));
    s_level = 0;
    TEST_ASSERT_EQUAL_INT(0, count_lit_dots(GColorRed));
}

void test_ring_shows_the_step_goal(void) {
    clay_get_settings()->DotRings[0] = DOT_RING_STEPS;
    clay_get_settings()->StepGoal = 8000;
    TEST_ASSERT_EQUAL_INT(0, count_lit_dots(GColorBlue));
    s_steps = 10;
    TEST_ASSERT_EQUAL_INT(1, count_lit_dots(GColorBlue));
    s_steps = 7999;
    TEST_ASSERT_EQUAL_INT(59, count_lit_dots(GColorBlue));
    s_steps = 8000;
    TEST_ASSERT_EQUAL_INT(60, count_lit_dots(GColorBlue));
    s_steps = 100000;
    TEST_ASSERT_EQUAL_INT(60, count_lit_dots(GColorBlue));
}

void test_ring_starts_at_the_top_and_runs_clockwise(void) {
    count_lit_dots(GColorGreen);
    const GRect top = get_graphics_fill_rect_calls()[0].rect;
    const GRect right = get_graphics_fill_rect_calls()[15].rect;
    TEST_ASSERT_EQUAL_INT(130, top.origin.x + 1);
    TEST_ASSERT_LESS_THAN_INT(8, top.origin.y);
    TEST_ASSERT_GREATER_THAN_INT(250, right.origin.x);
    TEST_ASSERT_EQUAL_INT(130, right.origin.y + 1);
}

void test_large_dots_stay_between_the_rows_and_the_rim(void) {
    clay_get_settings()->DotWidth = 5;
    clay_get_settings()->DotAutoScale = false;
    clay_get_settings()->DotScaleFactor = 3.0f;
    reset_graphics_fill_rect_calls();
    ring_update_proc((Layer *) 1, NULL);
    for (int i = 0; i < 60; i++) {
        const GRect dot = get_graphics_fill_rect_calls()[i].rect;
        TEST_ASSERT_EQUAL_INT(5, dot.size.w);
        const int x = dot.origin.x + 2 - 130;
        const int y = dot.origin.y + 2 - 130;
        TEST_ASSERT_GREATER_THAN_INT(122 * 122, x * x + y * y);
        TEST_ASSERT_LESS_THAN_INT(128 * 128, x * x + y * y);
    }
}

void test_only_lit_dots_glow(void) {
    s_level = 50;
    s_mock_glow_level = 1;
    reset_graphics_fill_rect_calls();
    ring_update_proc((Layer *) 1, NULL);
    s_mock_glow_level = 0;
    TEST_ASSERT_EQUAL_INT(60 + 30, get_graphics_fill_rect_call_count());
    // The dot is in the middle of its glow
    const GRect glow = get_graphics_fill_rect_calls()[0].rect;
    const GRect dot = get_graphics_fill_rect_calls()[30].rect;
    TEST_ASSERT_EQUAL_INT(dot.origin.x - 1, glow.origin.x);
    TEST_ASSERT_EQUAL_INT(dot.origin.y - 1, glow.origin.y);
    TEST_ASSERT_EQUAL_INT(dot.size.w + 2, glow.size.w);
}

void test_ring_shows_the_seconds(void) {
    clay_get_settings()->DotRings[0] = DOT_RING_SECONDS;
    s_theme.TimeTextColor = GColorWhite;
    TEST_ASSERT_EQUAL_INT(0, count_lit_dots(GColorWhite));
    s_shows_seconds = true;
    TEST_ASSERT_EQUAL_INT(34, count_lit_dots(GColorWhite));
    s_shows_seconds = false;
}

// Rings that are turned off leave no gap, and the rings don't touch each other
void test_several_rings(void) {
    clay_get_settings()->DotRings[0] = DOT_RING_OFF;
    clay_get_settings()->DotRings[1] = DOT_RING_BATTERY;
    clay_get_settings()->DotRings[2] = DOT_RING_STEPS;
    s_steps = 100000;
    reset_graphics_fill_rect_calls();
    ring_update_proc((Layer *) 1, NULL);
    TEST_ASSERT_EQUAL_INT(120, get_graphics_fill_rect_call_count());
    const GraphicsFillRectCall *outer = &get_graphics_fill_rect_calls()[0];
    const GraphicsFillRectCall *inner = &get_graphics_fill_rect_calls()[60];
    TEST_ASSERT_TRUE(gcolor_equal(GColorGreen, outer->fill_color));
    TEST_ASSERT_TRUE(gcolor_equal(GColorBlue, inner->fill_color));
    TEST_ASSERT_LESS_THAN_INT(8, outer->rect.origin.y);
    TEST_ASSERT_GREATER_THAN_INT(outer->rect.origin.y + outer->rect.size.h, inner->rect.origin.y);
}

void test_ring_can_be_turned_off(void) {
    dot_ring_create((Layer *) 1);
    TEST_ASSERT_EQUAL_INT(1, s_layer_count);
    dot_ring_update();
    dot_ring_destroy();

    clay_get_settings()->DotRings[0] = DOT_RING_OFF;
    dot_ring_create((Layer *) 1);
    TEST_ASSERT_EQUAL_INT(1, s_layer_count);
    dot_ring_update();
    dot_ring_destroy();
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_ring_shows_the_battery);
    RUN_TEST(test_ring_shows_the_step_goal);
    RUN_TEST(test_ring_starts_at_the_top_and_runs_clockwise);
    RUN_TEST(test_large_dots_stay_between_the_rows_and_the_rim);
    RUN_TEST(test_only_lit_dots_glow);
    RUN_TEST(test_ring_shows_the_seconds);
    RUN_TEST(test_several_rings);
    RUN_TEST(test_ring_can_be_turned_off);
    return UNITY_END();
}

#else

void test_no_ring_on_rectangular_screens(void) {
    dot_ring_create((Layer *) 1);
    dot_ring_update();
    dot_ring_destroy();
    TEST_ASSERT_EQUAL_INT(0, s_layer_count);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_no_ring_on_rectangular_screens);
    return UNITY_END();
}

#endif

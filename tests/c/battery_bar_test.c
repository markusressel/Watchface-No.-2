#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

// Mock dependencies
#include "../../src/c/settings/clay_settings.h"
#include "../../src/c/ui/theme.h"

ClaySettings s_settings;
ClaySettings *clay_get_settings() { return &s_settings; }

static Theme s_theme = {
    .BatteryOutlineColor = {.argb = 0b11111111},
    .BatteryFillColor = {.argb = 0b11001100},
    .BatteryLowColor = {.argb = 0b11110000}
};
Theme *theme_get_theme() { return &s_theme; }

// battery.h mocks
int s_battery_level = 100;
bool s_battery_charging = false;
int battery_get_level() { return s_battery_level; }
bool battery_is_charging() { return s_battery_charging; }


#include "ui_state_mock.h"

// layer_factory.h mocks
#include "../../src/c/ui/layer_factory.h"
static GRect s_last_builder_bounds;
Layer* layer_factory_create_custom_layer(LayerBuilder builder, LayerUpdateProc update_proc) {
    s_last_builder_bounds = builder.bounds;
    Layer *layer = layer_create(builder.bounds);
    layer_set_update_proc(layer, update_proc);
    return layer;
}

#include "../../src/c/ui/graphics/dot_metrics.c"
#include "launch_animation_mock.h"
#include "../../src/c/ui/layer/battery_bar.c"

void setUp(void) {
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.DotHeight = 3;
    s_settings.DotWidth = 3;
    s_settings.DotVerticalGap = 1;
    s_settings.DotHorizontalGap = 1;
    s_settings.DotScaleFactor = 1.0f;
    s_settings.LowBatteryThreshold = 20;

    s_battery_level = 100;
    s_battery_charging = false;
    s_row_count = 0;
    s_active_battery_layers = 0;
    charging_animation = NULL;

    mock_animation_reset();
    reset_graphics_fill_rect_calls();
}

void tearDown(void) {
}

void test_battery_bar_layer_create_destroy(void) {
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_battery_bar_layer(builder);
    TEST_ASSERT_NOT_NULL(layer);
    TEST_ASSERT_EQUAL_INT(1, s_active_battery_layers);

    destroy_battery_bar_layer(layer);
    TEST_ASSERT_EQUAL_INT(0, s_active_battery_layers);
}

void test_battery_bar_update_proc_full(void) {
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_battery_bar_layer(builder);
    s_battery_level = 100;
    s_current_battery_level = 100;

    // Trigger update proc
    battery_update_proc(layer, NULL);

    // Should have drawn something
    TEST_ASSERT_TRUE(get_graphics_fill_rect_call_count() > 0);
    
    destroy_battery_bar_layer(layer);
}

void test_battery_bar_animation_state(void) {
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_battery_bar_layer(builder);
    TEST_ASSERT_FALSE(s_mock_animation_exists);

    s_battery_charging = true;
    update_battery_bar();
    TEST_ASSERT_TRUE(s_mock_animation_exists);
    TEST_ASSERT_EQUAL_UINT32(ANIMATION_PLAY_COUNT_INFINITE, s_mock_animation_play_count);

    s_battery_charging = false;
    update_battery_bar();
    TEST_ASSERT_FALSE(s_mock_animation_exists);
    // The animation must only be destroyed once
    TEST_ASSERT_EQUAL_INT(0, s_mock_animation_invalid_destroy_count);

    destroy_battery_bar_layer(layer);
}

void test_battery_bar_no_animation_without_layer(void) {
    s_battery_charging = true;
    update_battery_bar();
    TEST_ASSERT_FALSE(s_mock_animation_exists);
}

// Only the dots of the level glow, from the side where the bar starts to fill
void test_battery_level_glows(void) {
    Layer *layer = create_battery_bar_layer((LayerBuilder) {.bounds = GRect(0, 0, 144, 30)});
    s_current_battery_level = 100;
    battery_update_proc(layer, NULL);
    const GRect full = s_mock_glow_area;
    const GRect last_dot = get_graphics_fill_rect_calls()[get_graphics_fill_rect_call_count() - 1].rect;
    TEST_ASSERT_TRUE(s_mock_glow_to_left);
    TEST_ASSERT_EQUAL_INT(last_dot.origin.x, full.origin.x);
    TEST_ASSERT_EQUAL_INT(last_dot.origin.y, full.origin.y);
    TEST_ASSERT_EQUAL_INT(last_dot.size.h, full.size.h);
    s_current_battery_level = 50;
    battery_update_proc(layer, NULL);
    TEST_ASSERT_INT_WITHIN(5, full.size.w / 2, s_mock_glow_area.size.w);
    TEST_ASSERT_EQUAL_INT(full.origin.x + full.size.w, s_mock_glow_area.origin.x + s_mock_glow_area.size.w);
    destroy_battery_bar_layer(layer);
}

static int count_drawn_rects(Layer *layer) {
    reset_graphics_fill_rect_calls();
    battery_update_proc(layer, NULL);
    return get_graphics_fill_rect_call_count();
}

void test_battery_bar_shows_real_level_after_animation(void) {
    s_battery_level = 30;
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_battery_bar_layer(builder);
    update_battery_bar();
    const int rects_at_real_level = count_drawn_rects(layer);

    s_battery_charging = true;
    update_battery_bar();
    batteryChargingAnimUpdate(charging_animation, ANIMATION_NORMALIZED_MAX);
    TEST_ASSERT_GREATER_THAN_INT(rects_at_real_level, count_drawn_rects(layer));

    // Unplugged
    s_battery_charging = false;
    update_battery_bar();
    TEST_ASSERT_EQUAL_INT(rects_at_real_level, count_drawn_rects(layer));

    // A layout reload in the middle of the animation starts at the real level again
    s_battery_charging = true;
    update_battery_bar();
    batteryChargingAnimUpdate(charging_animation, ANIMATION_NORMALIZED_MAX);
    destroy_battery_bar_layer(layer);
    TEST_ASSERT_FALSE(s_mock_animation_exists);
    layer = create_battery_bar_layer(builder);
    TEST_ASSERT_EQUAL_INT(rects_at_real_level, count_drawn_rects(layer));

    destroy_battery_bar_layer(layer);
}

void test_update_battery_bar_triggers_mark_dirty(void) {
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_battery_bar_layer(builder);
    
    s_row_count = 1;
    s_mock_widgets[0] = WIDGET_BATTERY_BAR;
    s_mock_layers[0] = layer;

    update_battery_bar();
    // In our mock, layer_mark_dirty doesn't do anything visible, 
    // but we've verified it doesn't crash.
    
    destroy_battery_bar_layer(layer);
}

// Free space is on both sides on round screens, and only on the left on all others
#if defined(PBL_ROUND)
#define EXPECTED_X(free_width) ((free_width) / 2)
#else
#define EXPECTED_X(free_width) (free_width)
#endif

void test_battery_bar_layer_bounds_by_width(void) {
    LayerBuilder builder = { .bounds = GRect(0, 0, 140, 30) };
    
    // Default / Full (100)
    s_settings.BatteryWidth = 100;
    Layer *layer_full = create_battery_bar_layer(builder);
    TEST_ASSERT_EQUAL_INT(140, s_last_builder_bounds.size.w);
    TEST_ASSERT_EQUAL_INT(EXPECTED_X(0), s_last_builder_bounds.origin.x);
    destroy_battery_bar_layer(layer_full);

    // Half (50)
    s_settings.BatteryWidth = 50;
    Layer *layer_half = create_battery_bar_layer(builder);
    TEST_ASSERT_EQUAL_INT(70, s_last_builder_bounds.size.w);
    TEST_ASSERT_EQUAL_INT(EXPECTED_X(70), s_last_builder_bounds.origin.x);
    destroy_battery_bar_layer(layer_half);

    // Quarter (25)
    s_settings.BatteryWidth = 25;
    Layer *layer_quarter = create_battery_bar_layer(builder);
    TEST_ASSERT_EQUAL_INT(35, s_last_builder_bounds.size.w);
    TEST_ASSERT_EQUAL_INT(EXPECTED_X(105), s_last_builder_bounds.origin.x);
    destroy_battery_bar_layer(layer_quarter);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_battery_bar_layer_create_destroy);
    RUN_TEST(test_battery_bar_update_proc_full);
    RUN_TEST(test_battery_level_glows);
    RUN_TEST(test_battery_bar_animation_state);
    RUN_TEST(test_battery_bar_no_animation_without_layer);
    RUN_TEST(test_battery_bar_shows_real_level_after_animation);
    RUN_TEST(test_update_battery_bar_triggers_mark_dirty);
    RUN_TEST(test_battery_bar_layer_bounds_by_width);
    return UNITY_END();
}

#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

// Mock dependencies
#include "../../src/c/settings/clay_settings.h"
ClaySettings s_settings;
ClaySettings *clay_get_settings() { return &s_settings; }

// phone_connection.h mocks
static bool s_connected = true;
bool phone_connection_is_connected() { return s_connected; }

// layer_factory.h mocks
#include "../../src/c/ui/layer_factory.h"
static GRect s_last_layer_bounds;
Layer* layer_factory_create_custom_layer(LayerBuilder builder, LayerUpdateProc update_proc) {
    s_last_layer_bounds = builder.bounds;
    Layer *layer = layer_create(builder.bounds);
    layer_set_update_proc(layer, update_proc);
    return layer;
}

// debug_layer.h mocks
static int s_layers_when_borders_destroyed = -1;
void debug_layer_destroy_all_borders(void) {
    s_layers_when_borders_destroyed = mock_memory_alloc_count();
}

// theme.h mocks
#include "../../src/c/ui/theme.h"
GColor theme_visible_color(const GColor color) { return color; }

#if defined(PBL_ROUND)
#include <math.h>
#define TRIG_MAX_RATIO 0xffff
#define TRIG_MAX_ANGLE 0x10000
static int32_t sin_lookup(const int32_t angle) { return (int32_t) (sin(angle * 2 * M_PI / TRIG_MAX_ANGLE) * TRIG_MAX_RATIO); }
static int32_t cos_lookup(const int32_t angle) { return (int32_t) (cos(angle * 2 * M_PI / TRIG_MAX_ANGLE) * TRIG_MAX_RATIO); }

static GRect round_layer_get_bounds(const Layer *layer) { return GRect(0, 0, 260, 260); }
#define layer_get_bounds round_layer_get_bounds
#endif

#include "../../src/c/ui/layer/status.c"

void setUp(void) {
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.DotWidth = 3;
    s_settings.DotScaleFactor = 1.0f;
    s_connected = true;
    s_status_layer = NULL;
    reset_graphics_fill_rect_calls();
}

void tearDown(void) {
    if (s_status_layer) {
        layer_destroy(s_status_layer);
        s_status_layer = NULL;
    }
}

void test_status_layer_create_destroy(void) {
    Layer *parent = layer_create(GRect(0, 0, 144, 168));
    Layer *status = status_layer_create(parent);
    TEST_ASSERT_NOT_NULL(status);
    TEST_ASSERT_EQUAL_PTR(status, s_status_layer);
    
    const int layers_before_destroy = mock_memory_alloc_count();
    status_layer_destroy();
    TEST_ASSERT_NULL(s_status_layer);
    // A debug border must be destroyed before the layer it belongs to
    TEST_ASSERT_EQUAL_INT(layers_before_destroy, s_layers_when_borders_destroyed);
    
    layer_destroy(parent);
}

void test_status_layer_update_proc_connected(void) {
    Layer *parent = layer_create(GRect(0, 0, 144, 168));
    Layer *status = status_layer_create(parent);
    s_connected = true;
    
    // Trigger update proc
    status_layer_update_proc(status, NULL);
    
    // Should NOT have drawn anything (all segments clear)
    TEST_ASSERT_EQUAL_INT(0, get_graphics_fill_rect_call_count());
    
    layer_destroy(parent);
}

#if defined(PBL_ROUND)
void test_marker_is_a_dotted_arc_at_the_left_rim(void) {
    Layer *parent = layer_create(GRect(0, 0, 260, 260));
    Layer *status = status_layer_create(parent);
    s_connected = false;
    status_layer_update_proc(status, NULL);

    TEST_ASSERT_EQUAL_INT(MARKER_DOT_COUNT, get_graphics_fill_rect_call_count());
    for (int i = 0; i < MARKER_DOT_COUNT; i++) {
        const GRect dot = get_graphics_fill_rect_calls()[i].rect;
        TEST_ASSERT_TRUE(gcolor_equal(GColorRed, get_graphics_fill_rect_calls()[i].fill_color));
        TEST_ASSERT_LESS_THAN_INT(130, dot.origin.x);
        // Between the rows, which end 8 px before the rim, and the rim
        const int x = dot.origin.x + dot.size.w / 2 - 130;
        const int y = dot.origin.y + dot.size.h / 2 - 130;
        TEST_ASSERT_GREATER_THAN_INT(122 * 122, x * x + y * y);
        TEST_ASSERT_LESS_THAN_INT(129 * 129, x * x + y * y);
    }
    // The dot in the middle is on the horizontal axis
    TEST_ASSERT_EQUAL_INT(130, get_graphics_fill_rect_calls()[MARKER_DOT_COUNT / 2].rect.origin.y + 1);

    status_layer_destroy();
    layer_destroy(parent);
}
#else
void test_status_layer_update_proc_disconnected(void) {
    Layer *parent = layer_create(GRect(0, 0, 144, 168));
    Layer *status = status_layer_create(parent);
    s_connected = false;
    
    // Trigger update proc
    status_layer_update_proc(status, NULL);
    
    // Should have drawn 1 segment (phone connection)
    TEST_ASSERT_EQUAL_INT(1, get_graphics_fill_rect_call_count());
    TEST_ASSERT_TRUE(gcolor_equal(GColorRed, get_graphics_fill_rect_calls()[0].fill_color));
    
    layer_destroy(parent);
}
#endif

void test_status_layer_update_triggers_mark_dirty(void) {
    Layer *parent = layer_create(GRect(0, 0, 144, 168));
    status_layer_create(parent);
    
    status_layer_update();
    // Verified it doesn't crash.
    
    layer_destroy(parent);
}

#if !defined(PBL_ROUND)
static int drawn_width_when_disconnected(void) {
    Layer *parent = layer_create(GRect(0, 0, 144, 168));
    Layer *status = status_layer_create(parent);
    s_connected = false;
    reset_graphics_fill_rect_calls();
    status_layer_update_proc(status, NULL);
    status_layer_destroy();
    layer_destroy(parent);

    TEST_ASSERT_EQUAL_INT(1, get_graphics_fill_rect_call_count());
    const int width = get_graphics_fill_rect_calls()[0].rect.size.w;
    // The layer must not be narrower than its content
    TEST_ASSERT_EQUAL_INT(width, s_last_layer_bounds.size.w);
    return width;
}

void test_status_layer_manual_scale(void) {
    s_settings.DotAutoScale = false;
    s_settings.DotScaleFactor = 2.0f;
    TEST_ASSERT_EQUAL_INT(6, drawn_width_when_disconnected());
}

void test_status_layer_auto_scale_ignores_manual_factor(void) {
    s_settings.DotAutoScale = true;
    s_settings.DotScaleFactor = 2.0f;
    TEST_ASSERT_EQUAL_INT(3, drawn_width_when_disconnected());
}
#endif

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_status_layer_create_destroy);
    RUN_TEST(test_status_layer_update_proc_connected);
#if defined(PBL_ROUND)
    RUN_TEST(test_marker_is_a_dotted_arc_at_the_left_rim);
#else
    RUN_TEST(test_status_layer_update_proc_disconnected);
    RUN_TEST(test_status_layer_manual_scale);
    RUN_TEST(test_status_layer_auto_scale_ignores_manual_factor);
#endif
    RUN_TEST(test_status_layer_update_triggers_mark_dirty);
    return UNITY_END();
}

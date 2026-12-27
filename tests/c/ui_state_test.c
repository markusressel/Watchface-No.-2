#include "unity/unity.h"
#include <time.h>
#include <pebble.h>
#include "../../src/c/ui/ui_state.h"

// Mock dependencies
#include "../../src/c/ui/watch_layout.h"

// Provide dummy implementations for layer creation/destruction
Layer *create_time_layer(LayerBuilder builder) { return (Layer *) 1; }

void destroy_time_layer(Layer *layer) {
}

Layer *create_date_layer(LayerBuilder builder) { return (Layer *) 2; }

void destroy_date_layer(Layer *layer) {
}

Layer *create_weather_layer(LayerBuilder builder) { return (Layer *) 3; }

void destroy_weather_layer(Layer *layer) {
}

Layer *create_stepcount_layer(LayerBuilder builder) { return (Layer *) 4; }

void destroy_stepcount_layer(Layer *layer) {
}

Layer *create_heartrate_layer(LayerBuilder builder) { return (Layer *) 5; }

Layer *create_steps_or_heartrate_layer(LayerBuilder builder) { return (Layer *) 9; }
void destroy_steps_or_heartrate_layer(Layer *layer) {}

void destroy_heartrate_layer(Layer *layer) {
}

Layer *create_weather_forecast_layer(LayerBuilder builder) { return (Layer *) 6; }

void destroy_weather_forecast_layer(Layer *layer) {
}

Layer *create_battery_bar_layer(LayerBuilder builder) { return (Layer *) 7; }

void destroy_battery_bar_layer(Layer *layer) {
}

Layer *create_complication_layer(LayerBuilder builder) { return (Layer *) 8; }

void destroy_complication_layer(Layer *layer) {
}

void debug_layer_destroy_all_borders() {
}

#include "../../src/c/ui/widget_table.c"

// Mock watch_layout_make_builder
LayerBuilder watch_layout_make_builder(const WatchLayout *layout, Layer *parent, int row_index) {
    return (LayerBuilder)
    {
        .
        parent = parent
    };
}

#include "../../src/c/ui/ui_state.c"

void setUp(void) {
}

void tearDown(void) {
}

void test_ui_state_init(void) {
    Window *window = (Window *) 0x1234;
    ui_state_init(window);

    TEST_ASSERT_EQUAL_INT(0, s_ui_state.row_count);
    TEST_ASSERT_NULL(s_ui_state.row_layers[0].layer);
    TEST_ASSERT_EQUAL(WIDGET_COUNT, s_ui_state.row_layers[0].widget_id);
}

void test_ui_state_create_destroy_layers(void) {
    Window *window = (Window *) 0x1234;
    ui_state_init(window);

    WatchLayout layout;
    layout.row_count = 7;
    layout.rows[0].widget = WIDGET_TIME;
    layout.rows[1].widget = WIDGET_DATE;
    layout.rows[2].widget = WIDGET_WEATHER;
    layout.rows[3].widget = WIDGET_STEPCOUNT;
    layout.rows[4].widget = WIDGET_HEARTRATE;
    layout.rows[5].widget = WIDGET_WEATHER_FORECAST;
    layout.rows[6].widget = WIDGET_BATTERY_BAR;

    ui_state_create_layers(&layout);

    TEST_ASSERT_EQUAL_INT(7, s_ui_state.row_count);
    TEST_ASSERT_EQUAL_PTR((Layer *) 1, s_ui_state.row_layers[0].layer);
    TEST_ASSERT_EQUAL_PTR((Layer *) 2, s_ui_state.row_layers[1].layer);
    TEST_ASSERT_EQUAL_PTR((Layer *) 3, s_ui_state.row_layers[2].layer);
    TEST_ASSERT_EQUAL_PTR((Layer *) 4, s_ui_state.row_layers[3].layer);
    TEST_ASSERT_EQUAL_PTR((Layer *) 5, s_ui_state.row_layers[4].layer);
    TEST_ASSERT_EQUAL_PTR((Layer *) 6, s_ui_state.row_layers[5].layer);
    TEST_ASSERT_EQUAL_PTR((Layer *) 7, s_ui_state.row_layers[6].layer);

    TEST_ASSERT_EQUAL(WIDGET_TIME, s_ui_state.row_layers[0].widget_id);
    TEST_ASSERT_EQUAL(WIDGET_DATE, s_ui_state.row_layers[1].widget_id);
    TEST_ASSERT_EQUAL(WIDGET_WEATHER, s_ui_state.row_layers[2].widget_id);
    TEST_ASSERT_EQUAL(WIDGET_STEPCOUNT, s_ui_state.row_layers[3].widget_id);
    TEST_ASSERT_EQUAL(WIDGET_HEARTRATE, s_ui_state.row_layers[4].widget_id);
    TEST_ASSERT_EQUAL(WIDGET_WEATHER_FORECAST, s_ui_state.row_layers[5].widget_id);
    TEST_ASSERT_EQUAL(WIDGET_BATTERY_BAR, s_ui_state.row_layers[6].widget_id);

    ui_state_destroy_layers();

    TEST_ASSERT_EQUAL_INT(0, s_ui_state.row_count);
    TEST_ASSERT_NULL(s_ui_state.row_layers[0].layer);
}

void test_ui_state_deinit(void) {
    Window *window = (Window *) 0x1234;
    ui_state_init(window);

    WatchLayout layout;
    layout.row_count = 1;
    layout.rows[0].widget = WIDGET_TIME;
    ui_state_create_layers(&layout);

    TEST_ASSERT_EQUAL_INT(1, s_ui_state.row_count);

    ui_state_deinit();

    TEST_ASSERT_EQUAL_INT(0, s_ui_state.row_count);
}

static int s_visited_count;
static Layer *s_visited_layers[7];

static void visit(Layer *layer) {
    s_visited_layers[s_visited_count++] = layer;
}

void test_ui_state_for_each_layer_visits_all_rows_with_the_widget(void) {
    ui_state_init((Window *) 0x1234);
    WatchLayout layout = {
        .row_count = 5,
        .rows = {{WIDGET_DATE}, {WIDGET_TIME}, {WIDGET_DATE}, {WIDGET_WEATHER}, {WIDGET_TIME}, {WIDGET_DATE}},
    };
    ui_state_create_layers(&layout);

    s_visited_count = 0;
    ui_state_for_each_layer(WIDGET_DATE, visit);
    // The last row is not visible
    TEST_ASSERT_EQUAL_INT(2, s_visited_count);
    TEST_ASSERT_EQUAL_PTR((Layer *) 2, s_visited_layers[0]);

    ui_state_for_each_layer(WIDGET_HEARTRATE, visit);
    TEST_ASSERT_EQUAL_INT(2, s_visited_count);

    ui_state_destroy_layers();
    ui_state_for_each_layer(WIDGET_DATE, visit);
    TEST_ASSERT_EQUAL_INT(2, s_visited_count);
}

void test_widget_table_is_complete(void) {
    for (int i = 0; i < WIDGET_COUNT; i++) {
        TEST_ASSERT_NOT_NULL(WIDGET_TABLE[i].create);
        TEST_ASSERT_NOT_NULL(WIDGET_TABLE[i].destroy);
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_ui_state_init);
    RUN_TEST(test_ui_state_create_destroy_layers);
    RUN_TEST(test_ui_state_deinit);
    RUN_TEST(test_ui_state_for_each_layer_visits_all_rows_with_the_widget);
    RUN_TEST(test_widget_table_is_complete);
    return UNITY_END();
}
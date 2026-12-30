#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

#if defined(PBL_ROUND)
#include "round_mock.h"
#endif

// Mock dependencies
#include "../../src/c/ui/layer_factory.h"
#include "../../src/c/settings/clay_settings.h"
#include "../../src/c/ui/widget_table.h"

ClaySettings s_settings;
ClaySettings *clay_get_settings() { return &s_settings; }

LayerBuilder layer_builder_from_rect(Layer *parent, GRect bounds) {
    return (LayerBuilder)
    {
        .
        parent = parent,
        .
        bounds = bounds
    };
}

// Only the metrics are used here
const WidgetDescriptor WIDGET_TABLE[WIDGET_COUNT] = {
    [WIDGET_WEATHER] = {.x = 0, .width_margin = 3},
    [WIDGET_BATTERY_BAR] = {.x = 7, .width_margin = 10},
};

#include "../../src/c/settings/dot_rings.c"
#include "../../src/c/ui/graphics/rim.c"
#include "../../src/c/ui/watch_layout.c"
#include "../../src/c/ui/graphics/dot_metrics.c"

void setUp(void) {
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.DotHeight = 3;
    s_settings.DotVerticalGap = 3;
    s_settings.LayoutRowCount = 5;
    s_settings.RowWidgets[0] = WIDGET_WEATHER;
    s_settings.RowWidgets[1] = WIDGET_TIME;
    s_settings.RowWidgets[2] = WIDGET_DATE;
    s_settings.RowWidgets[3] = WIDGET_STEPCOUNT;
    s_settings.RowWidgets[4] = WIDGET_BATTERY_BAR;
    s_settings.DotAutoScale = false;
    s_settings.DotScaleFactor = 1.0f;
}

void tearDown(void) {
}

void test_build_layout_from_settings(void) {
    build_layout_from_settings(&s_settings);
    WatchLayout *layout = watch_layout_get_layout();

    TEST_ASSERT_EQUAL_INT(5, layout->row_count);
    TEST_ASSERT_EQUAL(WIDGET_WEATHER, layout->rows[0].widget);
    TEST_ASSERT_EQUAL(WIDGET_TIME, layout->rows[1].widget);
    TEST_ASSERT_EQUAL(WIDGET_DATE, layout->rows[2].widget);
}

#if defined(PBL_ROUND)
static void assert_rows_are_inside_of_circle(const int radius, const int min_width) {
    build_layout_from_settings(&s_settings);
    int previous_bottom = 0;
    for (int i = 0; i < 5; i++) {
        const GRect row = watch_layout_make_builder(watch_layout_get_layout(), (Layer *) 0x1234, i).bounds;
        TEST_ASSERT_GREATER_OR_EQUAL_INT(previous_bottom, row.origin.y);
        previous_bottom = row.origin.y + row.size.h;
        TEST_ASSERT_EQUAL_INT_MESSAGE(260, 2 * row.origin.x + row.size.w, "not centered");
        TEST_ASSERT_GREATER_THAN_INT_MESSAGE(min_width, row.size.w, "too narrow");

        const int x = row.size.w / 2;
        const int ys[] = {row.origin.y - 130, previous_bottom - 130};
        for (int corner = 0; corner < 2; corner++) {
            TEST_ASSERT_LESS_OR_EQUAL_INT_MESSAGE(radius * radius, x * x + ys[corner] * ys[corner], "outside of the circle");
        }
    }
}

void test_rows_are_inside_of_the_circle(void) {
    s_settings.TimeRowRatio = 1.2f;
    s_settings.DotAutoScale = true;
    assert_rows_are_inside_of_circle(122, 100);
    s_settings.TimeRowRatio = 3.0f;
    assert_rows_are_inside_of_circle(122, 100);
    s_settings.DotAutoScale = false;
    assert_rows_are_inside_of_circle(122, 100);
}

// The rows make space for every additional ring
void test_rows_are_inside_of_the_rings(void) {
    s_settings.TimeRowRatio = 1.2f;
    s_settings.DotAutoScale = true;
    s_settings.DotWidth = 3;
    s_settings.DotRings[0] = DOT_RING_BATTERY;
    assert_rows_are_inside_of_circle(122, 100);
    s_settings.DotRings[2] = DOT_RING_STEPS;
    assert_rows_are_inside_of_circle(116, 80);
    s_settings.DotRings[1] = DOT_RING_SECONDS;
    assert_rows_are_inside_of_circle(110, 60);

    // The ring replaces the line below the time
    s_settings.ShowSeconds = SECONDS_ALWAYS;
    assert_rows_are_inside_of_circle(110, 60);
    TEST_ASSERT_EQUAL_INT(0, watch_layout_get_seconds_height());
}
#else
void test_watch_layout_make_builder_manual_scale(void) {
    build_layout_from_settings(&s_settings);
    WatchLayout *layout = watch_layout_get_layout();
    Layer *window_layer = (Layer *) 0x1234;

    // Row 0: Weather
    LayerBuilder builder0 = watch_layout_make_builder(layout, window_layer, 0);
    TEST_ASSERT_EQUAL_PTR(window_layer, builder0.parent);
    TEST_ASSERT_EQUAL_INT(0, builder0.bounds.origin.x);
    TEST_ASSERT_EQUAL_INT(5, builder0.bounds.origin.y); // EDGE_MARGIN
    TEST_ASSERT_EQUAL_INT(141, builder0.bounds.size.w); // 144 - 3
    TEST_ASSERT_EQUAL_INT(27, builder0.bounds.size.h); // (5*3) + (4*3) = 27

    // Row 1: Time
    LayerBuilder builder1 = watch_layout_make_builder(layout, window_layer, 1);
    TEST_ASSERT_EQUAL_INT(54, builder1.bounds.size.h); // (5*10) + (4*1) = 54 (gap is 1 because of scaled_dimension)
}
#endif

void test_watch_layout_make_builder_auto_scale(void) {
    s_settings.DotAutoScale = true;
    s_settings.TimeRowRatio = 1.5f;
    build_layout_from_settings(&s_settings);
    WatchLayout *layout = watch_layout_get_layout();
    Layer *window_layer = (Layer *) 0x1234;

    LayerBuilder builder1 = watch_layout_make_builder(layout, window_layer, 1);
    TEST_ASSERT_TRUE(builder1.bounds.size.h > 0);
}

// The AM/PM marker in the time row has the dots of the other rows, so it needs their height
void test_standard_row_height(void) {
    for (int auto_scale = 0; auto_scale <= 1; auto_scale++) {
        s_settings.DotAutoScale = auto_scale;
        s_settings.TimeRowRatio = 1.5f;
        build_layout_from_settings(&s_settings);
        const GRect row = watch_layout_make_builder(watch_layout_get_layout(), (Layer *) 0x1234, 0).bounds;
        TEST_ASSERT_GREATER_THAN_INT(0, row.size.h);
        TEST_ASSERT_EQUAL_INT(row.size.h, watch_layout_get_standard_row_height());
    }
}

static int row_gap(const int row_index) {
    const GRect row = watch_layout_make_builder(watch_layout_get_layout(), (Layer *) 0x1234, row_index).bounds;
    const GRect next = watch_layout_make_builder(watch_layout_get_layout(), (Layer *) 0x1234, row_index + 1).bounds;
    return next.origin.y - (row.origin.y + row.size.h);
}

static void use_default_rows(void) {
    s_settings.DotAutoScale = true;
    s_settings.RowWidgets[0] = WIDGET_WEATHER_FORECAST;
    s_settings.RowWidgets[1] = WIDGET_WEATHER;
    s_settings.RowWidgets[2] = WIDGET_TIME;
    s_settings.RowWidgets[3] = WIDGET_DATE;
    s_settings.RowWidgets[4] = WIDGET_BATTERY_BAR;
    s_settings.RowWidgets[5] = WIDGET_STEPCOUNT;
    s_settings.RowWidgets[6] = WIDGET_HEARTRATE;
}

typedef struct {
    int screen_height;
    int rows;
    int percent;
    int standard_height;
    int time_height;
    int standard_gap;
    int time_gap;
} ExpectedRows;

// The default settings of all watches. The dots keep their size, 7 rows only fit with a smaller time.
void test_gaps_of_the_default_rows(void) {
    static const ExpectedRows EXPECTED[] = {
        {168, 5, 120, 27, 35, 5, 6}, // basalt, diorite, flint
        {228, 6, 130, 27, 40, 7, 11}, // emery
        {260, 5, 120, 36, 45, 6, 7}, // gabbro
    };
    use_default_rows();
#if defined(PBL_ROUND)
    const ExpectedRows *expected = &EXPECTED[2];
#elif defined(PBL_PLATFORM_EMERY)
    const ExpectedRows *expected = &EXPECTED[1];
#else
    const ExpectedRows *expected = &EXPECTED[0];
#endif
    s_settings.LayoutRowCount = expected->rows;
    s_settings.TimeRowRatio = (float) expected->percent / 100.0f;
    build_layout_from_settings(&s_settings);
    RowMetrics metrics;
    compute_auto_rows(watch_layout_get_layout(), expected->screen_height, &metrics);
    TEST_ASSERT_EQUAL_INT(expected->standard_height, metrics.heights[1]);
    TEST_ASSERT_EQUAL_INT(expected->time_height, metrics.heights[2]);
    TEST_ASSERT_EQUAL_INT(expected->standard_gap, metrics.standard_gap);
    TEST_ASSERT_EQUAL_INT(expected->time_gap, metrics.time_gap);
}

// Rows can be told apart, whatever the settings are
void test_gaps_between_rows_are_larger_than_between_dots(void) {
#if defined(PBL_ROUND)
    const int screen_height = 260;
#elif defined(PBL_PLATFORM_EMERY)
    const int screen_height = 228;
#else
    const int screen_height = 168;
#endif
    use_default_rows();
    for (int time_row = 0; time_row < WATCH_LAYOUT_MIN_ROWS; time_row++) {
        use_default_rows();
        s_settings.RowWidgets[2] = s_settings.RowWidgets[time_row];
        s_settings.RowWidgets[time_row] = WIDGET_TIME;
        for (int rows = WATCH_LAYOUT_MIN_ROWS; rows <= WATCH_LAYOUT_MAX_ROWS; rows++) {
            for (int percent = 100; percent <= 300; percent += 10) {
                for (int dot = 1; dot <= 5; dot++) {
                    for (int gap = 1; gap <= 5; gap++) {
                        s_settings.LayoutRowCount = rows;
                        s_settings.TimeRowRatio = (float) percent / 100.0f;
                        s_settings.DotHeight = dot;
                        s_settings.DotVerticalGap = gap;
                        build_layout_from_settings(&s_settings);
                        const WatchLayout *layout = watch_layout_get_layout();
                        RowMetrics metrics;
                        compute_auto_rows(layout, screen_height, &metrics);

                        char message[96];
                        snprintf(message, sizeof(message), "time in row %d of %d, %d%%, dot %d, gap %d", time_row, rows, percent, dot, gap);
                        const DotBaseMetrics base = {.dot_width = dot, .dot_height = dot, .gap_vertical = gap};
                        const DotMetrics dots = dot_metrics_scale(base, true, 1.0f, watch_layout_get_standard_row_height());
                        TEST_ASSERT_GREATER_THAN_INT_MESSAGE((int) dots.gap_vertical, metrics.standard_gap, message);
                        TEST_ASSERT_GREATER_THAN_INT_MESSAGE(metrics.standard_gap, metrics.time_gap, message);
                        const int time_gaps = count_time_gaps(layout);
                        const int bottom = metrics.top + sum_of_heights(layout, &metrics) + time_gaps * metrics.time_gap
                                           + (rows - 1 - time_gaps) * metrics.standard_gap;
                        TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(MIN_EDGE_MARGIN, metrics.top, message);
                        TEST_ASSERT_LESS_OR_EQUAL_INT_MESSAGE(screen_height - MIN_EDGE_MARGIN, bottom, message);
                    }
                }
            }
        }
    }
}

// The line of the seconds belongs to the time: the next row is farther away than the time is
void test_seconds_line_is_grouped_with_the_time(void) {
#if defined(PBL_ROUND)
    const int screen_height = 260;
#elif defined(PBL_PLATFORM_EMERY)
    const int screen_height = 228;
#else
    const int screen_height = 168;
#endif
    use_default_rows();
    for (int rows = WATCH_LAYOUT_MIN_ROWS; rows <= WATCH_LAYOUT_MAX_ROWS; rows++) {
        for (int percent = 100; percent <= 200; percent += 10) {
            s_settings.LayoutRowCount = rows;
            s_settings.TimeRowRatio = (float) percent / 100.0f;
            RowMetrics metrics;

            s_settings.ShowSeconds = false;
            build_layout_from_settings(&s_settings);
            compute_auto_rows(watch_layout_get_layout(), screen_height, &metrics);
            TEST_ASSERT_EQUAL_INT(0, watch_layout_get_seconds_height());
            const int graph_height = metrics.heights[0];

            s_settings.ShowSeconds = true;
            build_layout_from_settings(&s_settings);
            compute_auto_rows(watch_layout_get_layout(), screen_height, &metrics);
            TEST_ASSERT_LESS_OR_EQUAL_INT_MESSAGE(graph_height, metrics.heights[0], "the graph is higher with the seconds");
#if defined(PBL_ROUND) || defined(PBL_PLATFORM_EMERY)
            const bool is_default = rows == (screen_height == 260 ? 5 : 6) && percent == (screen_height == 260 ? 120 : 130);
            if (is_default) TEST_ASSERT_EQUAL_INT(graph_height, metrics.heights[0]);
#endif
            const int line_height = watch_layout_get_seconds_height() - SECONDS_LINE_GAP;
            TEST_ASSERT_GREATER_THAN_INT(0, line_height);
            TEST_ASSERT_EQUAL_INT(0, (metrics.heights[2] - watch_layout_get_seconds_height()) % 5);
            TEST_ASSERT_GREATER_THAN_INT(SECONDS_LINE_GAP, metrics.time_gap);
            TEST_ASSERT_GREATER_THAN_INT(metrics.standard_gap, metrics.time_gap);
        }
    }
}

void test_manual_scale_has_larger_gaps_next_to_the_time(void) {
    s_settings.DotScaleFactor = 0.5f;
    build_layout_from_settings(&s_settings);
    TEST_ASSERT_GREATER_THAN_INT(row_gap(2), row_gap(0));
    TEST_ASSERT_EQUAL_INT(row_gap(0), row_gap(1));
    TEST_ASSERT_EQUAL_INT(row_gap(2), row_gap(3));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_build_layout_from_settings);
#if defined(PBL_ROUND)
    RUN_TEST(test_rows_are_inside_of_the_circle);
    RUN_TEST(test_rows_are_inside_of_the_rings);
#else
    RUN_TEST(test_watch_layout_make_builder_manual_scale);
#endif
    RUN_TEST(test_watch_layout_make_builder_auto_scale);
    RUN_TEST(test_standard_row_height);
    RUN_TEST(test_gaps_of_the_default_rows);
    RUN_TEST(test_gaps_between_rows_are_larger_than_between_dots);
    RUN_TEST(test_seconds_line_is_grouped_with_the_time);
    RUN_TEST(test_manual_scale_has_larger_gaps_next_to_the_time);
    return UNITY_END();
}
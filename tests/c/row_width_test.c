// Checks that the text of every widget fits into its row, using the real text layer and font

#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include "pebble/pebble.h"

// --- Layers that know their frame ---
#define MAX_LAYERS 32

static struct {
    Layer *layer;
    GRect frame;
} s_frames[MAX_LAYERS];
static int s_frame_count = 0;

static Layer *remember_frame(Layer *layer, const GRect frame) {
    TEST_ASSERT_LESS_THAN_INT(MAX_LAYERS, s_frame_count);
    s_frames[s_frame_count].layer = layer;
    s_frames[s_frame_count].frame = frame;
    s_frame_count++;
    return layer;
}

static GRect *frame_of(const Layer *layer) {
    for (int i = s_frame_count - 1; i >= 0; i--) {
        if (s_frames[i].layer == layer) return &s_frames[i].frame;
    }
    TEST_FAIL_MESSAGE("Unknown layer");
    return NULL;
}

static GRect framed_layer_get_bounds(const Layer *layer) {
    const GRect frame = *frame_of(layer);
    return GRect(0, 0, frame.size.w, frame.size.h);
}

static void framed_layer_set_frame(Layer *layer, const GRect frame) { *frame_of(layer) = frame; }

static Layer *framed_layer_create_with_data(const GRect frame, const size_t size) {
    return remember_frame(layer_create_with_data(frame, size), frame);
}

#define layer_get_bounds framed_layer_get_bounds
#define layer_set_frame framed_layer_set_frame
#define layer_create_with_data framed_layer_create_with_data

// --- Mocks ---
#include "../../src/c/settings/clay_settings.c"
#include "../../src/c/ui/theme.h"
#include "../../src/c/ui/layer_factory.h"
#include "../../src/c/weather/weather_data.h"

static Theme s_theme;
Theme *theme_get_theme() { return &s_theme; }

static WeatherData s_weather;
WeatherData *weather_get_data() { return &s_weather; }
int weather_get_current_temp(const WeatherData *data) { return data->CurrentTemperature; }

static int s_step_count = 0;
int health_get_step_count() { return s_step_count; }
void health_refresh_step_count() {}
int health_get_heartrate() { return 188; }

#include "ui_state_mock.h"

LayerBuilder layer_builder_from_rect(Layer *parent, const GRect bounds) {
    return (LayerBuilder){.parent = parent, .bounds = bounds};
}

Layer *layer_factory_create_custom_layer_with_data(const LayerBuilder builder, const LayerUpdateProc update_proc, const size_t size) {
    Layer *layer = layer_create_with_data(builder.bounds, size);
    memset(layer, 0, size);
    return layer;
}

#include "../../src/c/ui/graphics/dot_metrics.c"
#include "../../src/c/ui/graphics/pixel_matrix_drawer.c"
#include "../../src/c/ui/layer/dotted_text_layer.c"

DottedTextLayer *layer_factory_create_dotted_text_layer(const LayerBuilder builder, const GColor color, const HorizontalAlignment h_align, const VerticalAlignment v_align, const char *text) {
    DottedTextLayer *layer = dotted_text_layer_create(builder.bounds);
    dotted_text_layer_set_text(layer, text);
    return layer;
}

// 2028-12-26 is a Tuesday, all its digits but one are wide
static time_t mock_time(time_t *t) {
    struct tm date = {.tm_mday = 26, .tm_mon = 11, .tm_year = 128, .tm_hour = 20, .tm_min = 8, .tm_isdst = -1};
    return mktime(&date);
}

#define time mock_time
#include "../../src/c/ui/layer/date.c"
#include "../../src/c/ui/layer/time.c"
#undef time
#include "../../src/c/ui/layer/weather.c"
#include "../../src/c/ui/layer/stepcount.c"
#include "../../src/c/ui/layer/heartrate.c"

// Sizes of a row with the default settings. The time row is higher than the others.
typedef struct {
    int width;
    int height;
    int time_height;
} Row;

static const Row SMALL = {.width = 141, .height = 27, .time_height = 35}; // 144x168, 5 rows
static const Row LARGE = {.width = 197, .height = 27, .time_height = 41}; // 200x228, 6 rows
static const Row *const ROWS[] = {&SMALL, &LARGE};

#define FOR_EACH_ROW(row) for (size_t r = 0; r < ARRAY_LENGTH(ROWS); r++) for (const Row *row = ROWS[r]; row; row = NULL)

static LayerBuilder builder_for(const int width, const int height) {
    return (LayerBuilder){.parent = NULL, .bounds = GRect(0, 0, width, height)};
}

void setUp(void) {
    clay_reset_to_default_settings(clay_get_settings());
    s_frame_count = 0;
    s_row_count = 0;
    s_step_count = 0;
    memset(&s_weather, 0, sizeof(s_weather));
    s_weather.ForecastStartTimestamp = 1;
}

void tearDown(void) {}

// The parts of a row have to be next to each other between the left and the right edge, and aligned like the row
static void assert_parts_fit(DottedTextLayer *const parts[], const int count, const int row_width) {
    int left = -1;
    int right = 0;
    for (int i = 0; i < count; i++) {
        const int width = dotted_text_layer_get_content_width(parts[i]);
        if (width == 0) continue;
        const GRect frame = *frame_of(parts[i]);
        TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(right, frame.origin.x, "starts too far left");
        TEST_ASSERT_LESS_OR_EQUAL_INT_MESSAGE(frame.size.w, width, "wider than its frame");
        if (left < 0) left = frame.origin.x;
        right = frame.origin.x + frame.size.w;
    }
#if defined(PBL_ROUND)
    TEST_ASSERT_INT_WITHIN_MESSAGE(1, left, row_width - right, "not centered");
#else
    TEST_ASSERT_EQUAL_INT_MESSAGE(row_width, right, "not aligned to the right edge");
#endif
}

static void check_date(const Row *row) {
    Layer *layer = create_date_layer(builder_for(row->width, row->height));
    date_layer_update_proc(layer, NULL);
    const DateLayerData *data = layer_get_data(layer);
    assert_parts_fit(data->parts, DATE_PART_COUNT, row->width);
    destroy_date_layer(layer);
}

void test_date_fits(void) {
    FOR_EACH_ROW(row) check_date(row);
}

void test_date_with_weekday_and_year_fits(void) {
    clay_get_settings()->ShowWeekdayAbbreviation = true;
    clay_get_settings()->WeekdayAbbreviationUppercase = true;
    clay_get_settings()->ShowYear = true;
    FOR_EACH_ROW(row) check_date(row);
    clay_get_settings()->DateFormat = DATE_FORMAT_MONTH_DAY; // the separators are wider
    FOR_EACH_ROW(row) check_date(row);
}

static void check_weather(const Row *row) {
    Layer *layer = create_weather_layer(builder_for(row->width, row->height));
    weather_layer_update_proc(layer, NULL);
    const WeatherLayerData *data = layer_get_data(layer);
    DottedTextLayer *const parts[] = {
        data->slots[0], data->separators[0], data->slots[1], data->separators[1], data->slots[2]
    };
    assert_parts_fit(parts, ARRAY_LENGTH(parts), row->width);
    destroy_weather_layer(layer);
}

void test_weather_fits(void) {
    s_weather.MaxTemperature = 260;
    s_weather.CurrentTemperature = 200;
    s_weather.MinTemperature = 260;
    FOR_EACH_ROW(row) check_weather(row);
}

void test_weather_with_frost_fits(void) {
    s_weather.MaxTemperature = -200;
    s_weather.CurrentTemperature = -220;
    s_weather.MinTemperature = -260;
    FOR_EACH_ROW(row) check_weather(row);
}

void test_weather_in_fahrenheit_fits(void) {
    clay_get_settings()->TemperatureUnit = TEMPERATURE_UNIT_FAHRENHEIT;
    s_weather.MaxTemperature = 422; // 108 degrees Fahrenheit
    s_weather.CurrentTemperature = 422;
    s_weather.MinTemperature = 422;
    FOR_EACH_ROW(row) check_weather(row);
}

static void assert_text_fits(DottedTextLayer *layer, const int row_width) {
    TEST_ASSERT_LESS_OR_EQUAL_INT(row_width, dotted_text_layer_get_content_width(layer));
}

static DottedTextLayer *time_text(Layer *layer) {
    return ((const TimeLayerData *) layer_get_data(layer))->text;
}

void test_time_with_am_pm_marker_fits(void) {
    clay_get_settings()->ShowAmPm = true;
    s_clock_is_24h_style = false;
    for (int seconds = 0; seconds <= 1; seconds++) {
        clay_get_settings()->ShowSeconds = seconds;
        FOR_EACH_ROW(row) {
            Layer *layer = create_time_layer(builder_for(row->width, row->time_height));
            time_layer_update_proc(layer, NULL);
            const GRect text = *frame_of(time_text(layer));
            const int marker_right = text.origin.x + text.size.w + MARKER_SPACING
                                     + marker_width(marker_dot_size(row->time_height));
            TEST_ASSERT_GREATER_OR_EQUAL_INT(0, text.origin.x);
#if defined(PBL_ROUND)
            TEST_ASSERT_INT_WITHIN(1, text.origin.x, row->width - marker_right);
#else
            TEST_ASSERT_EQUAL_INT(row->width, marker_right);
#endif
            destroy_time_layer(layer);
        }
    }
    s_clock_is_24h_style = true;
}

void test_time_fits(void) {
    for (int seconds = 0; seconds <= 1; seconds++) {
        for (int digit_width = 3; digit_width <= 5; digit_width++) {
            clay_get_settings()->ShowSeconds = seconds;
            clay_get_settings()->DigitWidth = digit_width;
            FOR_EACH_ROW(row) {
                Layer *layer = create_time_layer(builder_for(row->width, row->time_height));
                assert_text_fits(time_text(layer), row->width);
                destroy_time_layer(layer);
            }
        }
    }
}

// The "1" is narrow. The time must not change its size when it appears.
void test_time_size_does_not_depend_on_the_digits(void) {
    clay_get_settings()->ShowSeconds = true;
    Layer *container = create_time_layer(builder_for(SMALL.width, SMALL.time_height));
    DottedTextLayer *layer = time_text(container);
    const float dot_width = dotted_text_layer_get_dot_width(layer);
    dotted_text_layer_set_text(layer, "11:11:11");
    TEST_ASSERT_EQUAL_FLOAT(dot_width, dotted_text_layer_get_dot_width(layer));
    destroy_time_layer(container);
}

void test_steps_and_heart_rate_fit_with_large_dots(void) {
    ClaySettings *settings = clay_get_settings();
    settings->DotWidth = 5;
    settings->DotHorizontalGap = 5;
    settings->DigitWidth = 5;
    s_step_count = 28888;
    FOR_EACH_ROW(row) {
        Layer *steps = create_stepcount_layer(builder_for(row->width, row->height));
        assert_text_fits(steps, row->width);
        destroy_stepcount_layer(steps);
        Layer *heart_rate = create_heartrate_layer(builder_for(row->width, row->height));
        assert_text_fits(heart_rate, row->width);
        destroy_heartrate_layer(heart_rate);
    }
}

// Text that fits keeps the dots of the settings, and the gaps are narrowed before the dots shrink
void test_only_wide_text_is_changed(void) {
    DottedTextLayer *layer = dotted_text_layer_create(GRect(0, 0, SMALL.width, SMALL.height));
    dotted_text_layer_set_text(layer, "2026");
    TEST_ASSERT_TRUE(dotted_text_layer_fit_width(layer));
    TEST_ASSERT_EQUAL_FLOAT(3, scale_dots(get_layer_data(layer), SMALL.height).dot_width);
    TEST_ASSERT_EQUAL_FLOAT(3, scale_dots(get_layer_data(layer), SMALL.height).gap_horizontal);

    dotted_text_layer_set_text(layer, "202620");
    TEST_ASSERT_TRUE(dotted_text_layer_fit_width(layer));
    TEST_ASSERT_EQUAL_FLOAT(3, scale_dots(get_layer_data(layer), SMALL.height).dot_width);
    TEST_ASSERT_EQUAL_FLOAT(2, scale_dots(get_layer_data(layer), SMALL.height).gap_horizontal);

    // Back to the original size
    dotted_text_layer_set_text(layer, "2026");
    TEST_ASSERT_TRUE(dotted_text_layer_fit_width(layer));
    TEST_ASSERT_EQUAL_FLOAT(3, scale_dots(get_layer_data(layer), SMALL.height).gap_horizontal);
    dotted_text_layer_destroy(layer);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_date_fits);
    RUN_TEST(test_date_with_weekday_and_year_fits);
    RUN_TEST(test_weather_fits);
    RUN_TEST(test_weather_with_frost_fits);
    RUN_TEST(test_weather_in_fahrenheit_fits);
    RUN_TEST(test_time_fits);
    RUN_TEST(test_time_with_am_pm_marker_fits);
    RUN_TEST(test_time_size_does_not_depend_on_the_digits);
    RUN_TEST(test_steps_and_heart_rate_fit_with_large_dots);
    RUN_TEST(test_only_wide_text_is_changed);
    return UNITY_END();
}

#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

// Mock dependencies
#include "../../src/c/settings/clay_settings.h"
#include "../../src/c/ui/theme.h"
#include "../../src/c/ui/layer/dotted_text_layer.h"
#include "../../src/c/ui/layer_factory.h"
#include "../../src/c/ui/ui_state.h"

ClaySettings s_settings;
ClaySettings *clay_get_settings() { return &s_settings; }

static Theme s_theme = {
    .TimeTextColor = {.argb = 0b11111111}
};
Theme *theme_get_theme() { return &s_theme; }

// DottedTextLayer mocks
static char s_last_dotted_text[32];
void dotted_text_layer_set_text(DottedTextLayer *dotted_text_layer, const char *text) {
    if (text) strncpy(s_last_dotted_text, text, sizeof(s_last_dotted_text));
}
void dotted_text_layer_set_auto_scale(DottedTextLayer *dotted_text_layer, bool enabled) {}
void dotted_text_layer_set_scale_factor(DottedTextLayer *dotted_text_layer, float scale) {}
void dotted_text_layer_set_rendering_mode(DottedTextLayer *dotted_text_layer, DottedTextRenderingMode mode) {}
void dotted_text_layer_set_custom_metrics(DottedTextLayer *dotted_text_layer, int w, int h, int gh, int gv) {}
void dotted_text_layer_set_character_offset(DottedTextLayer *dotted_text_layer, int val, DottedTextOffsetUnit unit) {}
bool dotted_text_layer_fit_width(DottedTextLayer *dotted_text_layer) { return true; }
int dotted_text_layer_get_content_width(DottedTextLayer *dotted_text_layer) { return 100; }
void dotted_text_layer_destroy(DottedTextLayer *dotted_text_layer) { free(dotted_text_layer); }

#include "ui_state_mock.h"

static GRect s_text_frame;
void layer_set_frame(Layer *layer, const GRect frame) { s_text_frame = frame; }

// The letters of the AM/PM marker
static char s_letters[8];
static int s_letter_x;
static int s_letter_bottom;
int pixel_matrix_drawer_draw_char(
    GContext *ctx, const float start_x, const float start_y, const char character, const GColor color,
    const float dot_width, const float dot_height, const float gap_size_horizontal, const float gap_size_vertical,
    const bool align_right, const int digit_size, const DottedTextRenderingMode mode
) {
    const size_t length = strlen(s_letters);
    TEST_ASSERT_LESS_THAN(sizeof(s_letters) - 1, length);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(s_letter_bottom, (int) start_y);
    s_letters[length] = character;
    s_letters[length + 1] = '\0';
    s_letter_x = (int) start_x;
    s_letter_bottom = (int) (start_y + 5 * dot_height + 4 * gap_size_vertical);
    return 3;
}

// layer_factory.h mocks
LayerBuilder layer_builder_from_rect(Layer *parent, const GRect bounds) {
    return (LayerBuilder){.parent = parent, .bounds = bounds};
}

Layer *layer_factory_create_custom_layer_with_data(const LayerBuilder builder, const LayerUpdateProc update_proc, const size_t data_size) {
    return layer_create_with_data(builder.bounds, data_size);
}

static int s_text_layer_width;
DottedTextLayer *layer_factory_create_dotted_text_layer(LayerBuilder builder, GColor color, HorizontalAlignment h_align, VerticalAlignment v_align, const char *text) {
    s_text_layer_width = builder.bounds.size.w;
    DottedTextLayer *layer = layer_create(builder.bounds);
    return layer;
}

#include "../../src/c/ui/layer/time.c"

void setUp(void) {
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.DotScaleFactor = 1.0f;
    s_row_count = 0;
    s_clock_is_24h_style = true;
    memset(s_last_dotted_text, 0, sizeof(s_last_dotted_text));
}

void tearDown(void) {}

#define ROW_WIDTH 144 // of the mocked layer_get_bounds()

static void draw(Layer *layer) {
    s_letters[0] = '\0';
    s_letter_bottom = 0;
    time_layer_update_proc(layer, NULL);
}

static void check_marker(const char *expected_letters) {
    Layer *layer = create_time_layer((LayerBuilder){.bounds = GRect(0, 0, ROW_WIDTH, 35)});
    const int row_height = layer_get_bounds(layer).size.h;
    draw(layer);
    TEST_ASSERT_EQUAL_STRING(expected_letters, s_letters);
    if (expected_letters[0]) {
        // The text leaves space for the marker, which is next to it
        TEST_ASSERT_LESS_THAN_INT(ROW_WIDTH - 10, s_text_layer_width);
        TEST_ASSERT_EQUAL_INT(s_text_frame.origin.x + 100 + MARKER_SPACING, s_letter_x);
        TEST_ASSERT_LESS_OR_EQUAL_INT(row_height, s_letter_bottom);
    } else {
        TEST_ASSERT_EQUAL_INT(ROW_WIDTH, s_text_layer_width);
    }
    destroy_time_layer(layer);
}

void test_time_layer_create_destroy(void) {
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_time_layer(builder);
    TEST_ASSERT_NOT_NULL(layer);
    destroy_time_layer(layer);
}

// Selects a timezone where it is afternoon now, so that both formats differ. Returns the hour (13 to 23).
static int use_afternoon_timezone(void) {
    const time_t now = time(NULL);
    for (int offset = 0; offset < 24; offset++) {
        char timezone[16];
        snprintf(timezone, sizeof(timezone), "TST-%d", offset);
        setenv("TZ", timezone, 1);
        tzset();
        const int hour = localtime(&now)->tm_hour;
        if (hour >= 14 && hour <= 22) return hour;
    }
    TEST_FAIL_MESSAGE("No timezone found");
    return 0;
}

void test_hours_follow_the_clock_style(void) {
    const int hour = use_afternoon_timezone();
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };

    s_clock_is_24h_style = true;
    Layer *layer = create_time_layer(builder);
    TEST_ASSERT_EQUAL_INT(hour, atoi(s_last_dotted_text));
    destroy_time_layer(layer);

    s_clock_is_24h_style = false;
    layer = create_time_layer(builder);
    TEST_ASSERT_EQUAL_INT(hour - 12, atoi(s_last_dotted_text));
    destroy_time_layer(layer);
}

void test_update_time_24h(void) {
    s_clock_is_24h_style = true;
    s_settings.ShowSeconds = false;
    
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_time_layer(builder);
    
    // Format should be "HH:MM" (5 chars)
    TEST_ASSERT_EQUAL_INT(5, strlen(s_last_dotted_text));
    TEST_ASSERT_EQUAL(':', s_last_dotted_text[2]);
    
    destroy_time_layer(layer);
}

void test_update_time_12h_with_seconds(void) {
    s_clock_is_24h_style = false;
    s_settings.ShowSeconds = true;
    
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_time_layer(builder);
    
    // Format should be "II:MM:SS" (8 chars)
    TEST_ASSERT_EQUAL_INT(8, strlen(s_last_dotted_text));
    TEST_ASSERT_EQUAL(':', s_last_dotted_text[2]);
    TEST_ASSERT_EQUAL(':', s_last_dotted_text[5]);
    
    destroy_time_layer(layer);
}

void test_update_time_triggers_from_ui_state(void) {
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_time_layer(builder);
    
    s_row_count = 1;
    s_mock_widgets[0] = WIDGET_TIME;
    s_mock_layers[0] = layer;
    
    update_time_layer();
    TEST_ASSERT_TRUE(strlen(s_last_dotted_text) > 0);
    
    destroy_time_layer(layer);
}

// Selects a timezone where it is morning now
static void use_morning_timezone(void) {
    char timezone[16];
    const int hour = use_afternoon_timezone();
    const time_t now = time(NULL);
    // Between 2 and 10 o'clock
    const int utc_hour = gmtime(&now)->tm_hour;
    snprintf(timezone, sizeof(timezone), "TST%d", (utc_hour - (hour - 12) + 24) % 24);
    setenv("TZ", timezone, 1);
    tzset();
    TEST_ASSERT_LESS_THAN_INT(12, localtime(&now)->tm_hour);
}

void test_am_pm_marker(void) {
    s_settings.ShowAmPm = true;
    s_clock_is_24h_style = false;
    use_afternoon_timezone();
    check_marker("PM");
    use_morning_timezone();
    check_marker("AM");
}

void test_no_am_pm_marker_with_24h_clock_or_if_turned_off(void) {
    s_settings.ShowAmPm = true;
    s_clock_is_24h_style = true;
    check_marker("");
    s_settings.ShowAmPm = false;
    s_clock_is_24h_style = false;
    check_marker("");
}

void test_am_pm_marker_fits_into_the_row(void) {
    TEST_ASSERT_EQUAL_INT(3, marker_dot_size(60));
    TEST_ASSERT_EQUAL_INT(2, marker_dot_size(35)); // 144x168
    TEST_ASSERT_EQUAL_INT(1, marker_dot_size(20));
    for (int height = 20; height < 80; height++) {
        TEST_ASSERT_LESS_OR_EQUAL_INT(height, marker_height(marker_dot_size(height)));
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_time_layer_create_destroy);
    RUN_TEST(test_update_time_24h);
    RUN_TEST(test_hours_follow_the_clock_style);
    RUN_TEST(test_update_time_12h_with_seconds);
    RUN_TEST(test_update_time_triggers_from_ui_state);
    RUN_TEST(test_am_pm_marker);
    RUN_TEST(test_no_am_pm_marker_with_24h_clock_or_if_turned_off);
    RUN_TEST(test_am_pm_marker_fits_into_the_row);
    return UNITY_END();
}

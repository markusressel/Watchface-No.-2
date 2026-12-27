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
    .StepcountTextColor = {.argb = 0b11111111},
    .HeartrateTextColor = {.argb = 0b11110000}
};
Theme *theme_get_theme() { return &s_theme; }

// health_listener.h mocks
static int s_step_count = 0;
static int s_activity_heartrate = 0;
int health_get_activity_heartrate() { return s_activity_heartrate; }
int health_get_step_count() { return s_step_count; }
void health_refresh_step_count() { s_step_count = s_mock_step_count; }

// DottedTextLayer mocks
static char s_last_dotted_text[32];
void dotted_text_layer_set_text(DottedTextLayer *dotted_text_layer, const char *text) {
    if (text) strncpy(s_last_dotted_text, text, sizeof(s_last_dotted_text));
}
static GColor s_last_color;
void dotted_text_layer_set_color(DottedTextLayer *dotted_text_layer, GColor color) { s_last_color = color; }
void dotted_text_layer_set_auto_scale(DottedTextLayer *dotted_text_layer, bool enabled) {}
void dotted_text_layer_set_scale_factor(DottedTextLayer *dotted_text_layer, float scale) {}
bool dotted_text_layer_fit_width(DottedTextLayer *dotted_text_layer) { return true; }
void dotted_text_layer_destroy(DottedTextLayer *dotted_text_layer) { free(dotted_text_layer); }

#include "ui_state_mock.h"

// layer_factory.h mocks
DottedTextLayer *layer_factory_create_dotted_text_layer(LayerBuilder builder, GColor color, HorizontalAlignment h_align, VerticalAlignment v_align, const char *text) {
    DottedTextLayer *layer = layer_create(builder.bounds);
    return layer;
}

#include "../../src/c/ui/layer/steps_or_heartrate.c"

void setUp(void) {
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.DotScaleFactor = 1.0f;
    s_row_count = 0;
    s_step_count = 0;
    s_mock_step_count = 0;
    s_activity_heartrate = 0;
    memset(s_last_dotted_text, 0, sizeof(s_last_dotted_text));
}

void tearDown(void) {}

static Layer *create_row(void) {
    Layer *layer = create_steps_or_heartrate_layer((LayerBuilder){.bounds = GRect(0, 0, 144, 30)});
    s_row_count = 1;
    s_mock_widgets[0] = WIDGET_STEPS_OR_HEARTRATE;
    s_mock_layers[0] = layer;
    return layer;
}

void test_shows_the_steps(void) {
    s_mock_step_count = 5000;
    Layer *layer = create_row();
    TEST_ASSERT_EQUAL_STRING("5000", s_last_dotted_text);
    TEST_ASSERT_EQUAL_UINT8(s_theme.StepcountTextColor.argb, s_last_color.argb);
    destroy_steps_or_heartrate_layer(layer);
}

void test_shows_the_heart_rate_during_an_activity(void) {
    s_mock_step_count = 5000;
    Layer *layer = create_row();

    s_activity_heartrate = 142;
    update_steps_or_heartrate();
    TEST_ASSERT_EQUAL(HEART_CHARACTER, s_last_dotted_text[0]);
    TEST_ASSERT_EQUAL_STRING("142", s_last_dotted_text + 1);
    TEST_ASSERT_EQUAL_UINT8(s_theme.HeartrateTextColor.argb, s_last_color.argb);

    // Back to the steps, also with their color
    s_activity_heartrate = 0;
    s_step_count = 6000;
    update_steps_or_heartrate();
    TEST_ASSERT_EQUAL_STRING("6000", s_last_dotted_text);
    TEST_ASSERT_EQUAL_UINT8(s_theme.StepcountTextColor.argb, s_last_color.argb);
    destroy_steps_or_heartrate_layer(layer);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_shows_the_steps);
    RUN_TEST(test_shows_the_heart_rate_during_an_activity);
    return UNITY_END();
}

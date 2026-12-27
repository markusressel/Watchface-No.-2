#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

// A row of a 144 px wide watch
#define ROW_BOUNDS GRect(0, 0, 141, 28)
static GRect row_get_bounds(const Layer *layer) {
    return ROW_BOUNDS;
}
#define layer_get_bounds row_get_bounds

#include "../../src/c/settings/clay_settings.c"
#include "../../src/c/ui/theme.h"
#include "../../src/c/ui/layer_factory.h"

static Theme s_theme;
Theme *theme_get_theme() { return &s_theme; }

// The real text layer, to test whether texts fit
#include "../../src/c/ui/graphics/dot_metrics.c"
#include "../../src/c/ui/graphics/pixel_matrix_drawer.c"
#include "../../src/c/ui/layer/dotted_text_layer.c"

DottedTextLayer *layer_factory_create_dotted_text_layer(LayerBuilder builder, GColor color, HorizontalAlignment h_align, VerticalAlignment v_align, const char *text) {
    return dotted_text_layer_create(builder.bounds);
}

#include "ui_state_mock.h"
#include "../../src/c/ui/layer/complication.c"

static Layer *add_row(void) {
    const LayerBuilder builder = {.bounds = ROW_BOUNDS};
    Layer *layer = create_complication_layer(builder);
    s_mock_widgets[s_row_count] = WIDGET_COMPLICATION;
    s_mock_layers[s_row_count] = layer;
    s_row_count++;
    return layer;
}

static void remove_rows(void) {
    for (int i = 0; i < s_row_count; i++) {
        destroy_complication_layer(s_mock_layers[i]);
    }
    s_row_count = 0;
}

static const char *text_of(Layer *layer) {
    return get_layer_data(layer)->text;
}

void setUp(void) {
    clay_reset_to_default_settings(clay_get_settings());
    s_texts[0] = '\0';
    s_row_count = 0;
}

void tearDown(void) {
    remove_rows();
}

void test_shows_dashes_without_data(void) {
    TEST_ASSERT_EQUAL_STRING("--", text_of(add_row()));
}

void test_every_row_shows_its_own_line(void) {
    Layer *first = add_row();
    Layer *second = add_row();
    Layer *third = add_row();

    complication_set_texts("18*C\n87%");
    TEST_ASSERT_EQUAL_STRING("18*C", text_of(first));
    TEST_ASSERT_EQUAL_STRING("87%", text_of(second));
    TEST_ASSERT_EQUAL_STRING("--", text_of(third));

    complication_set_texts("\n88%");
    TEST_ASSERT_EQUAL_STRING("--", text_of(first));
    TEST_ASSERT_EQUAL_STRING("88%", text_of(second));
}

void test_texts_survive_layout_reload(void) {
    add_row();
    add_row();
    complication_set_texts("A\nB");
    remove_rows();

    TEST_ASSERT_EQUAL_STRING("A", text_of(add_row()));
    TEST_ASSERT_EQUAL_STRING("B", text_of(add_row()));
}

void test_short_text_uses_the_configured_scale(void) {
    Layer *layer = add_row();
    complication_set_texts("87%");
    TEST_ASSERT_TRUE(get_layer_data(layer)->auto_scale);
    TEST_ASSERT_EQUAL_FLOAT(0, get_layer_data(layer)->fit_scale);

    clay_get_settings()->DotAutoScale = false;
    clay_get_settings()->DotScaleFactor = 0.5f;
    complication_set_texts("87%");
    TEST_ASSERT_FALSE(get_layer_data(layer)->auto_scale);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, get_layer_data(layer)->scale_factor);
}

void test_long_text_is_drawn_smaller(void) {
    Layer *layer = add_row();
    complication_set_texts("DESIGN REVIEW");
    TEST_ASSERT_EQUAL_STRING("DESIGN REVIEW", text_of(layer));
    TEST_ASSERT_LESS_OR_EQUAL_INT(141, dotted_text_layer_get_content_width(layer));

    TEST_ASSERT_GREATER_THAN_FLOAT(0, get_layer_data(layer)->fit_scale);

    // Back to the full size
    complication_set_texts("87%");
    TEST_ASSERT_EQUAL_FLOAT(0, get_layer_data(layer)->fit_scale);
}

void test_text_that_never_fits_is_cut_off(void) {
    Layer *layer = add_row();
    complication_set_texts("WWWWWWWWWWCCCCCCCCCCCCCCCCCC");
    TEST_ASSERT_LESS_OR_EQUAL_INT(141, dotted_text_layer_get_content_width(layer));
    TEST_ASSERT_GREATER_THAN_INT(10, strlen(text_of(layer)));
    TEST_ASSERT_EQUAL_INT(0, strncmp(text_of(layer), "WWWWWWWWWWCCC", strlen(text_of(layer)) < 13 ? strlen(text_of(layer)) : 13));
}

void test_too_long_message_does_not_overflow(void) {
    char texts[500];
    memset(texts, 'A', sizeof(texts) - 1);
    texts[sizeof(texts) - 1] = '\0';
    Layer *layer = add_row();
    complication_set_texts(texts);
    TEST_ASSERT_LESS_OR_EQUAL_INT(MAX_TEXT_LENGTH, strlen(text_of(layer)));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_shows_dashes_without_data);
    RUN_TEST(test_every_row_shows_its_own_line);
    RUN_TEST(test_texts_survive_layout_reload);
    RUN_TEST(test_short_text_uses_the_configured_scale);
    RUN_TEST(test_long_text_is_drawn_smaller);
    RUN_TEST(test_text_that_never_fits_is_cut_off);
    RUN_TEST(test_too_long_message_does_not_overflow);
    return UNITY_END();
}

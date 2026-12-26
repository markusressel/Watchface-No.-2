#include <pebble.h>

#include "complication.h"

#include "../../settings/clay_settings.h"
#include "../../ui/theme.h"
#include "dotted_text_layer.h"
#include "../../ui/layer_factory.h"
#include "../ui_state.h"

// Longest text of a row, src/js-modern/plugins/dot_text.js cuts them to the same length
#define MAX_TEXT_LENGTH 24
#define NO_DATA_TEXT "--"

// Text that is too wide for the screen is drawn smaller, down to dots of a single pixel
#define FIT_SCALE_MAX 2.0f
#define FIT_SCALE_MIN 0.3f
#define FIT_SCALE_STEP 0.1f

// The texts of all rows, separated by line breaks. They are kept while the layout is reloaded, but not stored: the phone
// sends current ones after every launch.
static char s_texts[WATCH_LAYOUT_MAX_ROWS * (MAX_TEXT_LENGTH + 1)];

static int s_row_index = 0;

static void get_text_of_row(const int row_index, char *buffer, const size_t buffer_size) {
    const char *start = s_texts;
    for (int i = 0; i < row_index; i++) {
        start = strchr(start, '\n');
        if (start == NULL) {
            break;
        }
        start++;
    }

    size_t length = start != NULL ? strcspn(start, "\n") : 0;
    if (length == 0) {
        strncpy(buffer, NO_DATA_TEXT, buffer_size);
        return;
    }
    if (length > buffer_size - 1) {
        length = buffer_size - 1;
    }
    memcpy(buffer, start, length);
    buffer[length] = '\0';
}

static void apply_scale_from_settings(DottedTextLayer *layer) {
    const ClaySettings *settings = clay_get_settings();
    if (settings->DotAutoScale) {
        dotted_text_layer_set_auto_scale(layer, true);
    } else {
        dotted_text_layer_set_scale_factor(layer, settings->DotScaleFactor);
    }
}

static void show_text_that_fits(DottedTextLayer *layer, char *text) {
    const int available_width = layer_get_bounds(layer).size.w;

    dotted_text_layer_set_vertical_alignment(layer, VERTICAL_ALIGN_TOP);
    apply_scale_from_settings(layer);
    dotted_text_layer_set_text(layer, text);
    const int full_width = dotted_text_layer_get_content_width(layer);
    if (full_width <= available_width) {
        return;
    }

    dotted_text_layer_set_vertical_alignment(layer, VERTICAL_ALIGN_CENTER);
    for (float scale = FIT_SCALE_MAX; scale > FIT_SCALE_MIN; scale -= FIT_SCALE_STEP) {
        dotted_text_layer_set_scale_factor(layer, scale);
        if (dotted_text_layer_get_content_width(layer) <= available_width) {
            return;
        }
    }

    // Too long even for the smallest size
    for (size_t length = strlen(text); length > 1; length--) {
        text[length - 1] = '\0';
        dotted_text_layer_set_text(layer, text);
        if (dotted_text_layer_get_content_width(layer) <= available_width) {
            return;
        }
    }
}

static void update_complication_for_layer(DottedTextLayer *layer) {
    char text[MAX_TEXT_LENGTH + 1];
    get_text_of_row(s_row_index, text, sizeof(text));
    s_row_index++;
    show_text_that_fits(layer, text);
}

static void count_row(Layer *layer) {
    s_row_index++;
}

void complication_set_texts(const char *texts) {
    strncpy(s_texts, texts, sizeof(s_texts) - 1);
    s_texts[sizeof(s_texts) - 1] = '\0';

    s_row_index = 0;
    ui_state_for_each_layer(WIDGET_COMPLICATION, update_complication_for_layer);
}

Layer *create_complication_layer(LayerBuilder builder) {
    DottedTextLayer *layer = layer_factory_create_dotted_text_layer(
        builder,
        theme_get_theme()->ComplicationTextColor,
        HORIZONTAL_ALIGN_RIGHT,
        VERTICAL_ALIGN_TOP,
        NULL
    );

    // The rows are created from top to bottom, so this one follows all existing ones
    s_row_index = 0;
    ui_state_for_each_layer(WIDGET_COMPLICATION, count_row);
    update_complication_for_layer(layer);

    return layer;
}

void destroy_complication_layer(Layer *layer) {
    dotted_text_layer_destroy(layer);
}

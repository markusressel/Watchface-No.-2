#include "time.h"

#include "dotted_text_layer.h"
#include "../../ui/theme.h"
#include "../../settings/clay_settings.h"
#include "../../ui/layer_factory.h"
#include "../ui_state.h"
#include "../graphics/pixel_matrix_drawer.h"

typedef struct TimeLayerData {
    DottedTextLayer *text;
    bool is_afternoon;
    int marker_dot_size; // 0 without a marker
} TimeLayerData;

// The marker for the 12-hour clock: the letters AM or PM on top of each other, to the right of the time. The first one
// is aligned to the top of the digits, the second one to the bottom.
#define MARKER_SPACING 4 // pixels between the time and the marker
#define MARKER_GAP 1 // pixels between the dots
#define MARKER_LETTER_GAP 2 // smallest number of pixels between the letters
#define MARKER_MAX_DOT_SIZE 3
#define MARKER_COLUMNS 3 // width of the letters in dots

static bool has_marker() {
    return clay_get_settings()->ShowAmPm && !clock_is_24h_style();
}

static int marker_letter_height(const int dot_size) {
    return DOT_MATRIX_ROWS * dot_size + (DOT_MATRIX_ROWS - 1) * MARKER_GAP;
}

static int marker_width(const int dot_size) {
    return MARKER_COLUMNS * dot_size + (MARKER_COLUMNS - 1) * MARKER_GAP;
}

static void draw_marker_letter(GContext *ctx, const char letter, const int x, const int y, const int dot_size) {
    pixel_matrix_drawer_draw_char(
        ctx, (float) x, (float) y, letter, theme_get_theme()->TimeTextColor,
        (float) dot_size, (float) dot_size, MARKER_GAP, MARKER_GAP,
        false, clay_get_settings()->DigitWidth
    );
}

static int digit_height(const TimeLayerData *data) {
    return DOT_MATRIX_ROWS * (int) dotted_text_layer_get_dot_width(data->text); // the dots are square
}

static void time_layer_update_proc(Layer *layer, GContext *ctx) {
    const TimeLayerData *data = layer_get_data(layer);
    const int dot_size = data->marker_dot_size;
    if (dot_size == 0) {
        return; // the text fills the whole row
    }
    const GRect bounds = layer_get_bounds(layer);

    const int text_width = dotted_text_layer_get_content_width(data->text);
    const int text_x = row_content_x(bounds.size.w, text_width + MARKER_SPACING + marker_width(dot_size));
    layer_set_frame(data->text, GRect(text_x, 0, text_width, bounds.size.h));

    const int marker_x = text_x + text_width + MARKER_SPACING;
    // Rounded like the position of the vertically centered text
    const int top = (bounds.size.h - digit_height(data) + 1) / 2;
    const int second_letter_offset = digit_height(data) - marker_letter_height(dot_size);
    draw_marker_letter(ctx, data->is_afternoon ? 'P' : 'A', marker_x, top, dot_size);
    draw_marker_letter(ctx, 'M', marker_x, top + second_letter_offset, dot_size);
}

// Fits the text into the row. With a marker, it uses the largest dots for it that fit the height of the digits, which
// in turn depends on the width that is left for them.
static void fit_time(TimeLayerData *data, const GSize row_size) {
    data->marker_dot_size = 0;
    if (!has_marker()) {
        dotted_text_layer_fit_width(data->text);
        return;
    }
    for (int dot_size = MARKER_MAX_DOT_SIZE; dot_size > 0; dot_size--) {
        const int text_width = row_size.w - MARKER_SPACING - marker_width(dot_size);
        layer_set_frame(data->text, GRect(0, 0, text_width, row_size.h));
        dotted_text_layer_fit_width(data->text);
        if (2 * marker_letter_height(dot_size) + MARKER_LETTER_GAP <= digit_height(data)) {
            data->marker_dot_size = dot_size;
            return;
        }
    }
    // The digits are too small for a marker
    layer_set_frame(data->text, GRect(0, 0, row_size.w, row_size.h));
    dotted_text_layer_fit_width(data->text);
}

static void update_time_for_layer(Layer *container) {
    TimeLayerData *data = layer_get_data(container);
    const time_t temp = time(NULL);
    const struct tm *tick_time = localtime(&temp);

    static char s_buffer[16];
    char time_format[16];
    strcpy(time_format, clock_is_24h_style() ? "%H:%M" : "%I:%M");
    if (clay_get_settings()->ShowSeconds) {
        strcat(time_format, ":%S");
    }

    strftime(s_buffer, sizeof(s_buffer), time_format, tick_time);
    dotted_text_layer_set_text(data->text, s_buffer);
    data->is_afternoon = tick_time->tm_hour >= 12;
    layer_mark_dirty(container);
}

void update_time_layer() {
    ui_state_for_each_layer(WIDGET_TIME, update_time_for_layer);
}

Layer *create_time_layer(LayerBuilder builder) {
    Layer *container = layer_factory_create_custom_layer_with_data(
        builder, time_layer_update_proc, sizeof(TimeLayerData)
    );
    TimeLayerData *data = layer_get_data(container);

    const GSize size = builder.bounds.size;
    DottedTextLayer *time_layer = layer_factory_create_dotted_text_layer(
        layer_builder_from_rect(container, GRect(0, 0, size.w, size.h)),
        theme_get_theme()->TimeTextColor,
        ROW_ALIGNMENT,
        VERTICAL_ALIGN_CENTER,
        "00:00"
    );
    data->text = time_layer;
    // For time, force square metrics so each block appears square.
    const int base_dot = 10;
    const int base_gap = 0;
    dotted_text_layer_set_custom_metrics(
        time_layer,
        base_dot,
        base_dot,
        base_gap,
        base_gap
    );
    dotted_text_layer_set_character_offset(
        time_layer,
        8, DOTTED_TEXT_OFFSET_UNIT_PIXELS
    );

    if (clay_get_settings()->DotAutoScale) {
        dotted_text_layer_set_auto_scale(time_layer, true);
    } else {
        dotted_text_layer_set_scale_factor(time_layer, clay_get_settings()->DotScaleFactor);
    }

    // Fit the widest time, so that the size doesn't change with the digits
    dotted_text_layer_set_text(time_layer, clay_get_settings()->ShowSeconds ? "00:00:00" : "00:00");
    fit_time(data, size);

    update_time_for_layer(container);

    return container;
}

void destroy_time_layer(Layer *layer) {
    const TimeLayerData *data = layer_get_data(layer);
    dotted_text_layer_destroy(data->text);
    layer_destroy(layer);
}

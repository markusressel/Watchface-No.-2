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
} TimeLayerData;

// The marker for the 12-hour clock: the letters AM or PM on top of each other, to the right of the time
#define MARKER_SPACING 4 // pixels between the time and the marker
#define MARKER_GAP 1 // pixels between the dots
#define MARKER_MAX_DOT_SIZE 3
#define MARKER_COLUMNS 3 // width of the letters in dots

static bool has_marker() {
    return clay_get_settings()->ShowAmPm && !clock_is_24h_style();
}

static int marker_letter_height(const int dot_size) {
    return DOT_MATRIX_ROWS * dot_size + (DOT_MATRIX_ROWS - 1) * MARKER_GAP;
}

// Height of both letters and the space between them
static int marker_height(const int dot_size) {
    return 2 * marker_letter_height(dot_size) + dot_size + MARKER_GAP;
}

static int marker_dot_size(const int row_height) {
    int dot_size = MARKER_MAX_DOT_SIZE;
    while (dot_size > 1 && marker_height(dot_size) > row_height) {
        dot_size--;
    }
    return dot_size;
}

static int marker_width(const int dot_size) {
    return MARKER_COLUMNS * dot_size + (MARKER_COLUMNS - 1) * MARKER_GAP;
}

static void draw_marker_letter(GContext *ctx, const char letter, const int x, const int y, const int dot_size) {
    pixel_matrix_drawer_draw_char(
        ctx, (float) x, (float) y, letter, theme_get_theme()->TimeTextColor,
        (float) dot_size, (float) dot_size, MARKER_GAP, MARKER_GAP,
        false, clay_get_settings()->DigitWidth, DOTTED_TEXT_RENDERING_MODE_PIXEL_PERFECT
    );
}

static void time_layer_update_proc(Layer *layer, GContext *ctx) {
    if (!has_marker()) {
        return; // the text fills the whole row
    }
    const TimeLayerData *data = layer_get_data(layer);
    const GRect bounds = layer_get_bounds(layer);
    const int dot_size = marker_dot_size(bounds.size.h);

    const int text_width = dotted_text_layer_get_content_width(data->text);
    const int text_x = row_content_x(bounds.size.w, text_width + MARKER_SPACING + marker_width(dot_size));
    layer_set_frame(data->text, GRect(text_x, 0, text_width, bounds.size.h));

    const int marker_x = text_x + text_width + MARKER_SPACING;
    const int marker_y = (bounds.size.h - marker_height(dot_size)) / 2;
    const int second_letter_y = marker_y + marker_height(dot_size) - marker_letter_height(dot_size);
    draw_marker_letter(ctx, data->is_afternoon ? 'P' : 'A', marker_x, marker_y, dot_size);
    draw_marker_letter(ctx, 'M', marker_x, second_letter_y, dot_size);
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
    const int reserved_width = has_marker() ? MARKER_SPACING + marker_width(marker_dot_size(size.h)) : 0;
    DottedTextLayer *time_layer = layer_factory_create_dotted_text_layer(
        layer_builder_from_rect(container, GRect(0, 0, size.w - reserved_width, size.h)),
        theme_get_theme()->TimeTextColor,
        ROW_ALIGNMENT,
        VERTICAL_ALIGN_CENTER,
        "00:00"
    );
    data->text = time_layer;
    dotted_text_layer_set_rendering_mode(time_layer, DOTTED_TEXT_RENDERING_MODE_SUBPIXEL);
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
    dotted_text_layer_fit_width(time_layer);

    update_time_for_layer(container);

    return container;
}

void destroy_time_layer(Layer *layer) {
    const TimeLayerData *data = layer_get_data(layer);
    dotted_text_layer_destroy(data->text);
    layer_destroy(layer);
}

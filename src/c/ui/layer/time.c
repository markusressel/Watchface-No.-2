#include "time.h"

#include "dotted_text_layer.h"
#include "../../ui/theme.h"
#include "../../settings/clay_settings.h"
#include "../../ui/layer_factory.h"
#include "../ui_state.h"
#include "../watch_layout.h"
#include "../graphics/dot_metrics.h"
#include "../graphics/pixel_matrix_drawer.h"

typedef struct TimeLayerData {
    DottedTextLayer *text;
    bool is_afternoon;
} TimeLayerData;

// The marker for the 12-hour clock is an "A" or a "P" to the right of the time. Its dots look like those of all the other
// rows, only the time has larger ones.

static bool has_marker() {
    return clay_get_settings()->ShowAmPm && !clock_is_24h_style();
}

// Returns the dots of the other rows
static DotMetrics marker_dots() {
    const ClaySettings *settings = clay_get_settings();
    return dot_metrics_scale(
        dot_metrics_base_from_settings(settings),
        settings->DotAutoScale,
        settings->DotScaleFactor,
        watch_layout_get_standard_row_height()
    );
}

static int marker_spacing(const DotMetrics *dots) {
    return 2 * (int) dots->dot_width; // the same as between characters
}

static int marker_width(const DotMetrics *dots) {
    // Both letters have the same width
    return pixel_matrix_drawer_char_pixel_width(
        'A', clay_get_settings()->DigitWidth, (int) dots->dot_width, (int) dots->gap_horizontal
    );
}

static void time_layer_update_proc(Layer *layer, GContext *ctx) {
    if (!has_marker()) {
        return; // the text fills the whole row
    }
    const TimeLayerData *data = layer_get_data(layer);
    const GRect bounds = layer_get_bounds(layer);
    const DotMetrics dots = marker_dots();

    const int text_width = dotted_text_layer_get_content_width(data->text);
    const int text_x = row_content_x(bounds.size.w, text_width + marker_spacing(&dots) + marker_width(&dots));
    layer_set_frame(data->text, GRect(text_x, 0, text_width, bounds.size.h));

    // Aligned to the bottom of the digits, or centered next to digits that are smaller than the letter
    const int digit_height = DOT_MATRIX_ROWS * (int) dotted_text_layer_get_dot_width(data->text); // square dots
    const int height = DOT_MATRIX_ROWS * (int) dots.dot_height + (DOT_MATRIX_ROWS - 1) * (int) dots.gap_vertical;
    const int digits_top = (bounds.size.h - digit_height + 1) / 2; // rounded like the position of the centered text
    const int y = height <= digit_height ? digits_top + digit_height - height : (bounds.size.h - height + 1) / 2;
    pixel_matrix_drawer_draw_char(
        ctx, (float) (text_x + text_width + marker_spacing(&dots)), (float) y,
        data->is_afternoon ? 'P' : 'A', theme_get_theme()->TimeTextColor,
        dots.dot_width, dots.dot_height, dots.gap_horizontal, dots.gap_vertical,
        false, clay_get_settings()->DigitWidth
    );
}

// Fits the text into the row, next to the marker
static void fit_time(const TimeLayerData *data, const GSize row_size) {
    if (has_marker()) {
        const DotMetrics dots = marker_dots();
        const int text_width = row_size.w - marker_spacing(&dots) - marker_width(&dots);
        layer_set_frame(data->text, GRect(0, 0, text_width, row_size.h));
    }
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

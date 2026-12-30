#include "time.h"

#include "dotted_text_layer.h"
#include "time_font.h"
#include "../../ui/theme.h"
#include "../../settings/clay_settings.h"
#include "../../system/tick_listener.h"
#include "../../ui/layer_factory.h"
#include "../ui_state.h"
#include "../launch_animation.h"
#include "../watch_layout.h"
#include "../graphics/dot_metrics.h"
#include "../graphics/pixel_matrix_drawer.h"

typedef struct TimeLayerData {
    DottedTextLayer *text; // NULL if the time is drawn with a font
    const TimeFontSize *font_size; // NULL if the time is drawn with dots
    GFont font;
    char time[8];
    bool is_afternoon;
    int seconds;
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

// Width that is left for the digits
static int digits_width(const int row_width) {
    if (!has_marker()) return row_width;
    const DotMetrics dots = marker_dots();
    return row_width - marker_spacing(&dots) - marker_width(&dots);
}

// Size of the row without the line of the seconds
static GSize time_size(const GSize row_size) {
    return GSize(row_size.w, row_size.h - watch_layout_get_seconds_height());
}

#if defined(PBL_COLOR)
// Returns a color between the background and the time, closer to the background
static GColor remaining_seconds_color() {
    const GColor time = theme_get_theme()->TimeTextColor;
    const GColor background = theme_get_theme()->BackgroundColor;
    return (GColor) {
        .a = 3,
        .r = (time.r + 2 * background.r + 1) / 3,
        .g = (time.g + 2 * background.g + 1) / 3,
        .b = (time.b + 2 * background.b + 1) / 3,
    };
}
#endif

static void fill_rect(GContext *ctx, const GRect rect, const GColor color) {
    if (rect.size.w <= 0) return;
    graphics_context_set_fill_color(ctx, color);
    graphics_fill_rect(ctx, rect, 0, GCornerNone);
}

// The seconds are a line of dots exactly as wide as the time, which fills up during a minute
static void draw_seconds(GContext *ctx, const int seconds, const GRect line) {
    const int dot_width = (int) marker_dots().dot_width;
    const int count = (line.size.w + 1) / (dot_width + 1);
    // Whole dots rarely add up to the width of the time. The first ones are a pixel wider then, which is hard to see.
    const int wider_dots = line.size.w + 1 - count * (dot_width + 1);
    const int filled_right = line.origin.x + line.size.w * seconds / 59;

    int x = line.origin.x;
    for (int i = 0; i < count; i++) {
        const int width = dot_width + (i < wider_dots ? 1 : 0);
        int filled_width = filled_right - x;
        if (filled_width < 0) filled_width = 0;
        if (filled_width > width) filled_width = width;
        fill_rect(ctx, GRect(x, line.origin.y, filled_width, line.size.h), theme_get_theme()->TimeTextColor);
#if defined(PBL_COLOR)
        fill_rect(
            ctx, GRect(x + filled_width, line.origin.y, width - filled_width, line.size.h), remaining_seconds_color()
        );
#else
        if (filled_width == 0) {
            const GPoint center = GPoint(x + dot_width / 2, line.origin.y + line.size.h / 2);
            fill_rect(ctx, GRect(center.x, center.y, 1, 1), theme_get_theme()->TimeTextColor);
        }
#endif
        x += width + 1;
    }
}

static void time_layer_update_proc(Layer *layer, GContext *ctx) {
    const TimeLayerData *data = layer_get_data(layer);
    const int seconds_height = watch_layout_get_seconds_height();
    if (!data->font_size && !has_marker() && seconds_height == 0) {
        return; // the text fills the whole row
    }
    const GRect bounds = {.size = time_size(layer_get_bounds(layer).size)};
    const int text_width = data->font_size
        ? time_font_text_width(data->font_size, data->time)
        : dotted_text_layer_get_content_width(data->text);
    const int text_x = row_content_x(bounds.size.w, text_width + bounds.size.w - digits_width(bounds.size.w));
    const int digit_height = data->font_size
        ? data->font_size->digit_height
        : DOT_MATRIX_ROWS * (int) dotted_text_layer_get_dot_width(data->text); // square dots

    if (data->font_size) {
        const GPoint position = GPoint(text_x, time_font_centered_y(bounds.size.h, digit_height));
        time_font_draw(ctx, data->font_size, data->font, data->time, position, theme_get_theme()->TimeTextColor);
    } else {
        layer_set_frame(data->text, GRect(text_x, 0, text_width, bounds.size.h));
    }
    if (seconds_height > 0 && tick_listener_shows_seconds()) {
        // Right below the digits, which can be smaller than the row
        const int digits_bottom = time_font_centered_y(bounds.size.h, digit_height) + digit_height;
        const GRect line = GRect(
            text_x, digits_bottom + SECONDS_LINE_GAP, text_width, seconds_height - SECONDS_LINE_GAP
        );
        draw_seconds(ctx, data->seconds, line);
        launch_animation_draw_glow(ctx, layer, line, false);
    }
    if (!has_marker()) {
        return;
    }

    // Aligned to the bottom of the digits, or centered next to digits that are smaller than the letter
    const DotMetrics dots = marker_dots();
    const int height = DOT_MATRIX_ROWS * (int) dots.dot_height + (DOT_MATRIX_ROWS - 1) * (int) dots.gap_vertical;
    const int digits_top = time_font_centered_y(bounds.size.h, digit_height); // rounded like the position of the centered text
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
        layer_set_frame(data->text, GRect(0, 0, digits_width(row_size.w), row_size.h));
    }
    dotted_text_layer_fit_width(data->text);
}

static void update_time_for_layer(Layer *container) {
    TimeLayerData *data = layer_get_data(container);
    const time_t temp = time(NULL);
    const struct tm *tick_time = localtime(&temp);

    strftime(data->time, sizeof(data->time), clock_is_24h_style() ? "%H:%M" : "%I:%M", tick_time);
    data->seconds = tick_time->tm_sec > 59 ? 59 : tick_time->tm_sec; // a leap second is the 60th
    if (data->text) {
        dotted_text_layer_set_text(data->text, data->time);
    }
    data->is_afternoon = tick_time->tm_hour >= 12;
    layer_mark_dirty(container);
}

void update_time_layer() {
    ui_state_for_each_layer(WIDGET_TIME, update_time_for_layer);
}

// Loads the font of the settings in the largest size that fits. Returns false if the time has to be drawn with dots.
static bool load_font(TimeLayerData *data, const GSize row_size, const char *widest_time) {
    const TimeFont font = clay_get_settings()->TimeFont;
    if (font == TIME_FONT_DOTS) {
        return false;
    }
    data->font_size = time_font_find_size(font, widest_time, GSize(digits_width(row_size.w), row_size.h));
    if (!data->font_size) {
        APP_LOG(APP_LOG_LEVEL_WARNING, "No size of font %d fits into %dx%d", font, row_size.w, row_size.h);
        return false;
    }
    data->font = time_font_load(data->font_size);
    if (!data->font) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to load font %d", font);
        data->font_size = NULL;
        return false;
    }
    return true;
}

static void create_dotted_text(Layer *container, TimeLayerData *data, const GSize size, const char *widest_time) {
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

    // The time and the line of the seconds would move otherwise
    dotted_text_layer_set_equal_digit_widths(time_layer, true);

    if (clay_get_settings()->DotAutoScale) {
        dotted_text_layer_set_auto_scale(time_layer, true);
    } else {
        dotted_text_layer_set_scale_factor(time_layer, clay_get_settings()->DotScaleFactor);
    }

    // Fit the widest time, so that the size doesn't change with the digits
    dotted_text_layer_set_text(time_layer, widest_time);
    fit_time(data, size);
}

Layer *create_time_layer(LayerBuilder builder) {
    Layer *container = layer_factory_create_custom_layer_with_data(
        builder, time_layer_update_proc, sizeof(TimeLayerData)
    );
    TimeLayerData *data = layer_get_data(container);
    *data = (TimeLayerData) {.text = NULL};
    layer_set_clips(container, false); // see SYSTEM_FONT_EXTRA_HEIGHT

    const GSize size = time_size(builder.bounds.size);
    const char *widest_time = "00:00";
    if (!load_font(data, size, widest_time)) {
        create_dotted_text(container, data, size, widest_time);
    }

    update_time_for_layer(container);

    return container;
}

void destroy_time_layer(Layer *layer) {
    const TimeLayerData *data = layer_get_data(layer);
    if (data->text) {
        dotted_text_layer_destroy(data->text);
    }
    if (data->font) {
        time_font_unload(data->font_size, data->font);
    }
    layer_destroy(layer);
}

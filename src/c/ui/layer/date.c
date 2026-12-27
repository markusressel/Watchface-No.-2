#include <pebble.h>

#include "date.h"

#include "../../settings/clay_settings.h"
#include "../../ui/theme.h"
#include "dotted_text_layer.h"
#include "../../ui/layer_factory.h"
#include "../ui_state.h"

typedef enum {
    DATE_PART_WEEKDAY = 0,
    DATE_PART_FIRST = 1, // day or month, see DateFormat
    DATE_PART_SEP1 = 2,
    DATE_PART_SECOND = 3, // the other one
    DATE_PART_SEP2 = 4,
    DATE_PART_YEAR = 5,
    DATE_PART_COUNT = 6
} DatePart;

typedef struct DateLayerData {
    DottedTextLayer *parts[DATE_PART_COUNT];
} DateLayerData;

#define UPPER(c) (((c) >= 'a' && (c) <= 'z') ? ((c) - 32) : (c))

// Pixels between a part and the next one, at least 1
static int spacing_after(const DateLayerData *data, const DatePart part) {
    const float dot_width = dotted_text_layer_get_dot_width(data->parts[DATE_PART_FIRST]);
    const int spacing = (int) ((part == DATE_PART_WEEKDAY ? 3.0f : 2.0f) * dot_width + 0.5f);
    return spacing < 1 ? 1 : spacing;
}

// Width of all parts with a text, including the space between them
static int get_date_width(void *context) {
    const DateLayerData *data = context;
    int total_width = 0;
    int spacing = 0;
    for (int i = 0; i < DATE_PART_COUNT; i++) {
        const int width = dotted_text_layer_get_content_width(data->parts[i]);
        if (width > 0) {
            total_width += spacing + width;
            spacing = spacing_after(data, i);
        }
    }
    return total_width;
}

static void date_layer_update_proc(Layer *layer, GContext *ctx) {
    DateLayerData *data = layer_get_data(layer);
    const GRect bounds = layer_get_bounds(layer);

    dotted_text_layers_fit_width(data->parts, DATE_PART_COUNT, bounds.size.w, get_date_width, data);

    // Position the parts
    int current_x = row_content_x(bounds.size.w, get_date_width(data));
    for (int i = 0; i < DATE_PART_COUNT; i++) {
        if (data->parts[i]) {
            const int width = dotted_text_layer_get_content_width(data->parts[i]);
            // Parts without a text keep their height, because the scale depends on it
            layer_set_frame((Layer *) data->parts[i], GRect(current_x, 0, width, bounds.size.h));
            if (width > 0) {
                current_x += width + spacing_after(data, i);
            }
        }
    }
}

// Shows a day or a month
static void set_number(DottedTextLayer *layer, const int number) {
    if (!layer) {
        return;
    }
    char buffer[8];
    snprintf(buffer, sizeof(buffer), clay_get_settings()->DateZeroPadding ? "%02d" : "%d", number);
    dotted_text_layer_set_text(layer, buffer);
}

static void update_date_for_layer(Layer *container_layer) {
    DateLayerData *data = layer_get_data(container_layer);
    if (data == NULL) {
        return;
    }

    // Get a tm structure
    time_t temp = time(NULL);
    const struct tm *tick_time = localtime(&temp);

    const ClaySettings *settings = clay_get_settings();
    Theme *theme = theme_get_theme();

    // 1. Set text on active parts
    if (data->parts[DATE_PART_WEEKDAY]) {
        if (settings->ShowWeekdayAbbreviation) {
            char weekday_buffer[8];
            strftime(weekday_buffer, sizeof(weekday_buffer), "%a", tick_time);
            weekday_buffer[2] = '\0';
            if (settings->WeekdayAbbreviationUppercase) {
                weekday_buffer[0] = UPPER(weekday_buffer[0]);
                weekday_buffer[1] = UPPER(weekday_buffer[1]);
            }
            dotted_text_layer_set_text(data->parts[DATE_PART_WEEKDAY], weekday_buffer);
        } else {
            dotted_text_layer_set_text(data->parts[DATE_PART_WEEKDAY], NULL);
        }
    }

    const bool is_month_first = settings->DateFormat == DATE_FORMAT_MONTH_DAY;
    set_number(data->parts[DATE_PART_FIRST], is_month_first ? tick_time->tm_mon + 1 : tick_time->tm_mday);
    set_number(data->parts[DATE_PART_SECOND], is_month_first ? tick_time->tm_mday : tick_time->tm_mon + 1);

    const char *separator = settings->DateFormat == DATE_FORMAT_DAY_MONTH_DOTS ? "." : "/";
    if (data->parts[DATE_PART_SEP1]) {
        dotted_text_layer_set_text(data->parts[DATE_PART_SEP1], separator);
    }
    if (data->parts[DATE_PART_SEP2]) {
        dotted_text_layer_set_text(data->parts[DATE_PART_SEP2], settings->ShowYear ? separator : NULL);
    }

    if (data->parts[DATE_PART_YEAR]) {
        if (settings->ShowYear) {
            char year_buffer[8];
            strftime(year_buffer, sizeof(year_buffer), "%y", tick_time);
            dotted_text_layer_set_text(data->parts[DATE_PART_YEAR], year_buffer);
        } else {
            dotted_text_layer_set_text(data->parts[DATE_PART_YEAR], NULL);
        }
    }

    // 2. Apply colors in a loop
    GColor colors[DATE_PART_COUNT] = {
        theme->WeekdayTextColor,
        theme->DateTextColor,
        theme->DateSeparatorColor,
        theme->DateTextColor,
        theme->DateSeparatorColor,
        theme->DateTextColor
    };
    for (int i = 0; i < DATE_PART_COUNT; i++) {
        if (data->parts[i]) {
            dotted_text_layer_set_color(data->parts[i], colors[i]);
        }
    }

    layer_mark_dirty(container_layer);
}

void update_date() {
    ui_state_for_each_layer(WIDGET_DATE, update_date_for_layer);
}

// creates the date layer
Layer *create_date_layer(LayerBuilder builder) {
    Layer *container = layer_factory_create_custom_layer_with_data(
        builder,
        date_layer_update_proc,
        sizeof(DateLayerData)
    );
    DateLayerData *data = layer_get_data(container);

    const ClaySettings *settings = clay_get_settings();
    LayerBuilder child_builder = layer_builder_from_rect(container, GRect(0, 0, builder.bounds.size.w, builder.bounds.size.h));

    for (int i = 0; i < DATE_PART_COUNT; i++) {
        data->parts[i] = layer_factory_create_dotted_text_layer(
            child_builder,
            GColorClear, // will be set by update_date_for_layer
            HORIZONTAL_ALIGN_LEFT,
            VERTICAL_ALIGN_TOP,
            NULL
        );
        if (settings->DotAutoScale) {
            dotted_text_layer_set_auto_scale(data->parts[i], true);
        } else {
            dotted_text_layer_set_scale_factor(data->parts[i], settings->DotScaleFactor);
        }
    }

    update_date_for_layer(container);

    return container;
}

// destroys the date layer
void destroy_date_layer(Layer *layer) {
    DateLayerData *data = layer_get_data(layer);
    for (int i = 0; i < DATE_PART_COUNT; i++) {
        if (data->parts[i]) {
            dotted_text_layer_destroy(data->parts[i]);
        }
    }
    layer_destroy(layer);
}

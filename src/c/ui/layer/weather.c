#include <pebble.h>
#include "weather.h"
#include "dotted_text_layer.h"
#include "../theme.h"
#include "../ui_state.h"
#include "../../settings/clay_settings.h"
#include "../../weather/weather_data.h"

static char s_buffer[32];

typedef enum WeatherValueType {
    WEATHER_VALUE_TYPE_NONE = 0,
    WEATHER_VALUE_TYPE_CURRENT = 1,
    WEATHER_VALUE_TYPE_MAX = 2,
    WEATHER_VALUE_TYPE_MIN = 3
} WeatherValueType;

typedef struct WeatherLayerData {
    DottedTextLayer *slots[3];
    DottedTextLayer *separators[2];
} WeatherLayerData;

static void weather_layer_update_proc(Layer *layer, GContext *ctx) {
    WeatherLayerData *data = layer_get_data(layer);
    GRect bounds = layer_get_bounds(layer);

    int slot_widths[3] = {0};
    int sep_widths[2] = {0};
    int total_width = 0;
    const int spacing = 2; // pixel gap between elements

    // 1. Calculate widths and visibility
    for (int i = 0; i < 3; i++) {
        if (data->slots[i]) {
            slot_widths[i] = dotted_text_layer_get_content_width(data->slots[i]);
            total_width += slot_widths[i];
        }
    }

    // Separators are visible only if both adjacent slots have content
    for (int i = 0; i < 2; i++) {
        if (data->separators[i]) {
            if (slot_widths[i] > 0 && slot_widths[i + 1] > 0) {
                dotted_text_layer_set_text(data->separators[i], "|");
                sep_widths[i] = dotted_text_layer_get_content_width(data->separators[i]);
                total_width += sep_widths[i];
            } else {
                dotted_text_layer_set_text(data->separators[i], NULL);
                sep_widths[i] = 0;
            }
        }
    }

    int visible_elements = 0;
    for (int i = 0; i < 3; i++) if (slot_widths[i] > 0) visible_elements++;
    for (int i = 0; i < 2; i++) if (sep_widths[i] > 0) visible_elements++;

    if (visible_elements > 0) {
        total_width += (visible_elements - 1) * spacing;
    }

    // 2. Position child layers (Right aligned)
    int current_x = bounds.size.w - total_width;
    for (int i = 0; i < 3; i++) {
        // Slot i
        if (data->slots[i] && slot_widths[i] > 0) {
            layer_set_frame(data->slots[i], GRect(current_x, 0, slot_widths[i], bounds.size.h));
            current_x += slot_widths[i] + spacing;
        }
        // Separator after slot i
        if (i < 2 && data->separators[i] && sep_widths[i] > 0) {
            layer_set_frame(data->separators[i], GRect(current_x, 0, sep_widths[i], bounds.size.h));
            current_x += sep_widths[i] + spacing;
        }
    }
}

static void update_weather_for_layer(Layer *weather_container_layer) {
    WeatherLayerData *layer_data = layer_get_data(weather_container_layer);
    const WeatherData *weather_data = weather_get_data();
    const ClaySettings *settings = clay_get_settings();
    Theme *theme = theme_get_theme();

    const int slot_configs[3] = {
        settings->WeatherSlot1,
        settings->WeatherSlot2,
        settings->WeatherSlot3
    };

    for (int i = 0; i < 3; i++) {
        if (layer_data->slots[i] == NULL) continue;

        int value = 0;
        GColor color = theme->WeatherTextColor;
        bool has_value = true;

        switch (slot_configs[i]) {
            case WEATHER_VALUE_TYPE_CURRENT:
                value = weather_get_current_temp(weather_data);
                color = theme->WeatherCurrentTempColor;
                break;
            case WEATHER_VALUE_TYPE_MAX:
                value = weather_data->MaxTemperature;
                color = theme->WeatherMaxTempColor;
                break;
            case WEATHER_VALUE_TYPE_MIN:
                value = weather_data->MinTemperature;
                color = theme->WeatherMinTempColor;
                break;
            default:
                has_value = false;
                break;
        }

        if (has_value) {
            if (weather_data->ForecastStartTimestamp > 0) {
                snprintf(s_buffer, sizeof(s_buffer), "%d", value);
            } else {
                // No data yet, expired, or cleared by the phone
                snprintf(s_buffer, sizeof(s_buffer), "--");
            }
            dotted_text_layer_set_text(layer_data->slots[i], s_buffer);
            dotted_text_layer_set_color(layer_data->slots[i], color);
        } else {
            dotted_text_layer_set_text(layer_data->slots[i], NULL);
        }
    }

    for (int i = 0; i < 2; i++) {
        if (layer_data->separators[i] != NULL) {
            dotted_text_layer_set_color(layer_data->separators[i], theme->WeatherSeparatorColor);
        }
    }

    layer_mark_dirty(weather_container_layer);
}

void update_weather() {
    ui_state_for_each_layer(WIDGET_WEATHER, update_weather_for_layer);
}

Layer *create_weather_layer(LayerBuilder builder) {
    Layer *container = layer_factory_create_custom_layer_with_data(
        builder,
        weather_layer_update_proc,
        sizeof(WeatherLayerData)
    );
    WeatherLayerData *data = layer_get_data(container);

    const ClaySettings *settings = clay_get_settings();
    Theme *theme = theme_get_theme();
    LayerBuilder child_builder = layer_builder_from_rect(container, GRect(0, 0, builder.bounds.size.w, builder.bounds.size.h));

    for (int i = 0; i < 3; i++) {
        data->slots[i] = layer_factory_create_dotted_text_layer(
            child_builder,
            theme->WeatherTextColor,
            HORIZONTAL_ALIGN_LEFT,
            VERTICAL_ALIGN_TOP,
            NULL
        );
        if (settings->DotAutoScale) {
            dotted_text_layer_set_auto_scale(data->slots[i], true);
        } else {
            dotted_text_layer_set_scale_factor(data->slots[i], settings->DotScaleFactor);
        }

        if (i < 2) {
            data->separators[i] = layer_factory_create_dotted_text_layer(
                child_builder,
                theme->WeatherSeparatorColor,
                HORIZONTAL_ALIGN_LEFT,
                VERTICAL_ALIGN_TOP,
                NULL
            );
            if (settings->DotAutoScale) {
                dotted_text_layer_set_auto_scale(data->separators[i], true);
            } else {
                dotted_text_layer_set_scale_factor(data->separators[i], settings->DotScaleFactor);
            }
        }
    }

    update_weather_for_layer(container);

    return container;
}

void destroy_weather_layer(Layer *layer) {
    WeatherLayerData *data = layer_get_data(layer);
    for (int i = 0; i < 3; i++) {
        if (data->slots[i]) {
            dotted_text_layer_destroy(data->slots[i]);
        }
        if (i < 2 && data->separators[i]) {
            dotted_text_layer_destroy(data->separators[i]);
        }
    }
    layer_destroy(layer);
}

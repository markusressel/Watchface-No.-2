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

#define ELEMENT_COUNT 5
// A vertical line. The "|" has an empty column on both sides, which would waste space here.
#define SEPARATOR "I"

// Pixels between a temperature and a separator: a bit more than between digits, as the separator looks like a "1"
static int element_spacing(const WeatherLayerData *data) {
    return dotted_text_layer_get_character_offset(data->slots[0]) * 4 / 3;
}

// Puts the slots and the separators between them into the order they are drawn in
static void get_elements(const WeatherLayerData *data, DottedTextLayer *elements[ELEMENT_COUNT]) {
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        elements[i] = i % 2 == 0 ? data->slots[i / 2] : data->separators[i / 2];
    }
}

// Width of all elements with a text, including the space between them
static int get_weather_width(void *context) {
    DottedTextLayer *elements[ELEMENT_COUNT];
    get_elements(context, elements);
    const int spacing = element_spacing(context);

    int total_width = 0;
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        const int width = dotted_text_layer_get_content_width(elements[i]);
        if (width > 0) {
            total_width += (total_width > 0 ? spacing : 0) + width;
        }
    }
    return total_width;
}

static void weather_layer_update_proc(Layer *layer, GContext *ctx) {
    WeatherLayerData *data = layer_get_data(layer);
    const GRect bounds = layer_get_bounds(layer);

    // Separators are visible only if both adjacent slots have content
    for (int i = 0; i < 2; i++) {
        if (data->separators[i]) {
            const bool is_visible = dotted_text_layer_get_content_width(data->slots[i]) > 0
                                    && dotted_text_layer_get_content_width(data->slots[i + 1]) > 0;
            dotted_text_layer_set_text(data->separators[i], is_visible ? SEPARATOR : NULL);
        }
    }

    DottedTextLayer *elements[ELEMENT_COUNT];
    get_elements(data, elements);
    dotted_text_layers_fit_width(elements, ELEMENT_COUNT, bounds.size.w, get_weather_width, data);

    // Position the elements
    const int spacing = element_spacing(data);
    int current_x = row_content_x(bounds.size.w, get_weather_width(data));
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        const int width = dotted_text_layer_get_content_width(elements[i]);
        if (width > 0) {
            layer_set_frame(elements[i], GRect(current_x, 0, width, bounds.size.h));
            current_x += width + spacing;
        }
    }
}

// Converts tenths of a degree Celsius to whole degrees of the selected unit
static int display_temperature(const int tenths_celsius) {
    const bool is_fahrenheit = clay_get_settings()->TemperatureUnit == TEMPERATURE_UNIT_FAHRENHEIT;
    const int divisor = is_fahrenheit ? 50 : 10;
    // Fahrenheit: (tenths / 10) * 9 / 5 + 32
    const int dividend = (is_fahrenheit ? 9 * tenths_celsius + 32 * 50 : tenths_celsius) + divisor / 2;
    // Round down, an integer division rounds negative numbers up
    return dividend >= 0 ? dividend / divisor : -((divisor - 1 - dividend) / divisor);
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
                snprintf(s_buffer, sizeof(s_buffer), "%d", display_temperature(value));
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

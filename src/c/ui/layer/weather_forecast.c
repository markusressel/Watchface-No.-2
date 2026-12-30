#include "weather_forecast.h"

#include <pebble.h>
#include <string.h>

#include "../../ui/theme.h"
#include "../../weather/weather_data.h"
#include "../graphics/graph_utils.h"
#include "../../settings/clay_settings.h"
#include "../../ui/layer_factory.h"
#include "../ui_state.h"
#include "../launch_animation.h"

#define FORECAST_POINTS_PER_HOUR 4
#define NUM_GRAPH_SERIES 2
// Smallest range of the temperature axis in tenths of a degree, so that tiny changes don't look like large ones
#define TEMPERATURE_MIN_SPAN 60

static const int s_rain_scale_steps[] = {25, 50, 100, 250, 500, 1000};

typedef struct {
    GraphDataSeries data[NUM_GRAPH_SERIES];
    GraphSeriesConfig series_configs[NUM_GRAPH_SERIES];
    GraphYAxisScalingConfig y_axis_scaling_configs[NUM_GRAPH_SERIES];
    GraphInstance forecast_graph;
    int last_rendered_indicator_x;
#if defined(PBL_COLOR)
    GraphColorStop temperature_color_stops[6];
    GraphColorStop rain_color_stops[5];
#endif
} WeatherForecastLayerData;

static int max_forecast_points() {
    return clay_get_settings()->SliderWeatherForecastPreviewHoursCount * FORECAST_POINTS_PER_HOUR;
}

// Position of the current time in forecast points
static float indicator_x_index() {
    const int diff_seconds = (int) (time(NULL) - weather_get_data()->ForecastStartTimestamp);
    // Each point is exactly 15 minutes (900 seconds)
    return (float) diff_seconds / 900.0f;
}

// Position of the current time in pixels
static int indicator_x(const WeatherForecastLayerData *data, const GRect bounds) {
    int max_dot_size = 1;
    for (int s = 0; s < NUM_GRAPH_SERIES; s++) {
        if (data->series_configs[s].dot_size > max_dot_size) {
            max_dot_size = data->series_configs[s].dot_size;
        }
    }

    const float pixels_per_index = (float) (bounds.size.w - max_dot_size) / (float) (max_forecast_points() - 1);
    return (int) (indicator_x_index() * pixels_per_index);
}

static void update_proc(Layer *layer, GContext *ctx) {
    WeatherForecastLayerData *data = layer_get_data(layer);
    const GRect bounds = layer_get_bounds(layer);
    const WeatherData *weather_data = weather_get_data();
    const int max_points = max_forecast_points();

    // Update rain data
    int rain_value_count = weather_data->RainForecastMmX10Count;
    const int *rain_render_values = weather_data->RainForecastMmX10;
    int rain_fallback_value[1];
    if (rain_value_count <= 0) {
        rain_fallback_value[0] = weather_data->RainNextHourMmX10;
        rain_render_values = rain_fallback_value;
        rain_value_count = 1;
    } else if (rain_value_count > max_points) {
        rain_value_count = max_points;
    }
    data->data[0].values = rain_render_values;
    data->data[0].value_count = rain_value_count;

    // Update temperature data
    int temp_value_count = weather_data->TemperatureForecastCount;
    const int *temp_render_values = weather_data->TemperatureForecast;
    int temp_fallback_value[1];
    if (temp_value_count <= 0) {
        temp_fallback_value[0] = weather_data->CurrentTemperature;
        temp_render_values = temp_fallback_value;
        temp_value_count = 1;
    } else if (temp_value_count > max_points) {
        temp_value_count = max_points;
    }
    data->data[1].values = temp_render_values;
    data->data[1].value_count = temp_value_count;

    // Update current time indicator
    if (weather_data->ForecastStartTimestamp > 0) {
        data->forecast_graph.config.axis.show_indicator_line = true;
        data->forecast_graph.config.axis.interpolate_indicator_line = true;
        data->forecast_graph.config.axis.indicator_line_x_index = indicator_x_index();
        data->forecast_graph.config.axis.indicator_line_color = theme_get_theme()->WeatherIndicatorColor;

        // Update the tracked pixel position to stay in sync
        data->last_rendered_indicator_x = indicator_x(data, bounds);
    } else {
        data->forecast_graph.config.axis.show_indicator_line = false;
    }

    graph_instance_draw(&data->forecast_graph, ctx, bounds);

    // The graph appears along its time axis
    const int visible_width = launch_animation_fill(bounds.size.w);
    if (visible_width < bounds.size.w) {
        graphics_context_set_fill_color(ctx, theme_get_theme()->BackgroundColor);
        graphics_fill_rect(ctx, GRect(visible_width, 0, bounds.size.w - visible_width, bounds.size.h), 0, GCornerNone);
    }
}

void update_weather_forecast() {
    ui_state_for_each_layer(WIDGET_WEATHER_FORECAST, layer_mark_dirty);
}

// Redraws the layer if the time indicator has moved by at least a pixel
static void update_indicator_for_layer(Layer *layer) {
    const WeatherForecastLayerData *data = layer_get_data(layer);
    if (indicator_x(data, layer_get_bounds(layer)) != data->last_rendered_indicator_x) {
        layer_mark_dirty(layer);
    }
}

void weather_forecast_tick_update() {
    if (weather_get_data()->ForecastStartTimestamp > 0) {
        ui_state_for_each_layer(WIDGET_WEATHER_FORECAST, update_indicator_for_layer);
    }
}

Layer *create_weather_forecast_layer(LayerBuilder builder) {
    Layer *layer = layer_factory_create_custom_layer_with_data(builder, update_proc, sizeof(WeatherForecastLayerData));
    if (layer == NULL) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to create temperature forecast layer");
        return NULL;
    }

    WeatherForecastLayerData *data = layer_get_data(layer);
    data->last_rendered_indicator_x = -1;

    const Theme *theme = theme_get_theme();

    // Rain Y-axis scaling
    data->y_axis_scaling_configs[0] = (GraphYAxisScalingConfig){
        .has_y_axis_range = true,
        .y_min = 0,
        .y_max = 0,
        .y_axis_max_scale_steps = s_rain_scale_steps,
        .y_axis_max_scale_step_count = (int) (sizeof(s_rain_scale_steps) / sizeof(s_rain_scale_steps[0])),
    };

    // Temperature Y-axis scaling (auto)
    data->y_axis_scaling_configs[1] = (GraphYAxisScalingConfig){
        .has_y_axis_range = false,
        .y_min_span = TEMPERATURE_MIN_SPAN,
    };

#if defined(PBL_COLOR)
    // In tenths of a degree, like the data
    data->temperature_color_stops[0] = (GraphColorStop){.value = -100, .color = theme->ForecastTempColorM10};
    data->temperature_color_stops[1] = (GraphColorStop){.value = 0, .color = theme->ForecastTempColor0};
    data->temperature_color_stops[2] = (GraphColorStop){.value = 100, .color = theme->ForecastTempColor10};
    data->temperature_color_stops[3] = (GraphColorStop){.value = 200, .color = theme->ForecastTempColor20};
    data->temperature_color_stops[4] = (GraphColorStop){.value = 300, .color = theme->ForecastTempColor30};
    data->temperature_color_stops[5] = (GraphColorStop){.value = 400, .color = theme->ForecastTempColor40};

    data->rain_color_stops[0] = (GraphColorStop){.value = 0, .color = theme->ForecastRainColor0};
    data->rain_color_stops[1] = (GraphColorStop){.value = 3, .color = theme->ForecastRainColor3};
    data->rain_color_stops[2] = (GraphColorStop){.value = 10, .color = theme->ForecastRainColor10};
    data->rain_color_stops[3] = (GraphColorStop){.value = 50, .color = theme->ForecastRainColor50};
    data->rain_color_stops[4] = (GraphColorStop){.value = 100, .color = theme->ForecastRainColor100};
#endif

    // Rain series config
    data->series_configs[0] = (GraphSeriesConfig){
        .graph_type = GRAPH_TYPE_LINE,
        .dot_size = 1,
        .min_interpolated_dot_distance_px = 0,
        .fill_area_under_line = true,
        .dither_fill_colors = true,
        .suppress_exact_zero_value = true,
        .interpolate_color_stops = true,
        .default_color = theme->WeatherTextColor,
#if defined(PBL_COLOR)
        .color_stops = data->rain_color_stops,
        .color_stop_count = 5,
#else
        .color_stops = NULL,
        .color_stop_count = 0,
#endif
        .y_axis_scaling = &data->y_axis_scaling_configs[0],
    };

    // Temperature series config
    data->series_configs[1] = (GraphSeriesConfig){
        .graph_type = GRAPH_TYPE_LINE,
        .dot_size = 1,
        .min_interpolated_dot_distance_px = 0,
        .fill_area_under_line = false,
        .dither_fill_colors = false,
        .suppress_exact_zero_value = false,
        .interpolate_color_stops = true,
        .default_color = theme->WeatherTextColor,
#if defined(PBL_COLOR)
        .color_stops = data->temperature_color_stops,
        .color_stop_count = 6,
#else
        .color_stops = NULL,
        .color_stop_count = 0,
#endif
        .y_axis_scaling = &data->y_axis_scaling_configs[1],
    };

    GraphDrawConfig draw_config = {
        .series = data->series_configs,
        .series_count = NUM_GRAPH_SERIES,
        .axis = {
            .tick_interval_x = FORECAST_POINTS_PER_HOUR,
            .tick_color_x = theme->WeatherAxisTickColor,
            .tick_length_y = 3,
        }
    };

    graph_instance_init(&data->forecast_graph, data->data, NUM_GRAPH_SERIES, &draw_config);

    layer_mark_dirty(layer);

    return layer;
}

void destroy_weather_forecast_layer(Layer *layer) {
    if (layer == NULL) {
        return;
    }
    layer_destroy(layer);
}

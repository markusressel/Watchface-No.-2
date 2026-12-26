// Tests the forecast graph on black and white platforms (diorite, flint), where PBL_COLOR is not defined.
#define MOCK_PBL_BW

#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

// Mock dependencies
#include "../../src/c/settings/clay_settings.h"
static ClaySettings s_settings;
ClaySettings *clay_get_settings() { return &s_settings; }

#include "../../src/c/ui/theme.h"
static Theme s_theme;
Theme *theme_get_theme() { return &s_theme; }

#include "../../src/c/ui/layer/weather.h"
static WeatherData s_weather_data;
WeatherData *weather_get_data() { return &s_weather_data; }

#include "../../src/c/ui/ui_state.h"
int ui_state_get_row_count() { return 0; }
WidgetId ui_state_get_widget_id(int row) { return WIDGET_COUNT; }
Layer *ui_state_get_layer(int row) { return NULL; }

#include "../../src/c/ui/layer_factory.h"
Layer *layer_factory_create_custom_layer_with_data(LayerBuilder builder, LayerUpdateProc update_proc, size_t data_size) {
    return layer_create_with_data(builder.bounds, data_size);
}

#include "../../src/c/ui/graphics/graph_utils.c"
#include "../../src/c/ui/layer/weather_forecast.c"

// The mocked layer is 168px high, minus 3px for the axis ticks and 1px for the dot size
#define DRAWABLE_HEIGHT 164

void setUp(void) {
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.SliderWeatherForecastPreviewHoursCount = 6;
    memset(&s_weather_data, 0, sizeof(WeatherData));
    memset(&s_theme, 0, sizeof(Theme));
    s_theme.WeatherTextColor = GColorWhite;
    s_theme.WeatherAxisTickColor = GColorDarkGray;
    reset_graphics_fill_rect_calls();
    reset_graphics_draw_line_calls();
}

void tearDown(void) {
}

static void draw_rain(int first, int second) {
    static int s_rain[2];
    s_rain[0] = first;
    s_rain[1] = second;
    s_weather_data.RainForecastMmX10 = s_rain;
    s_weather_data.RainForecastMmX10Count = 2;
    // The temperature is drawn as a line only, so all filled pixels belong to the rain area
    static int s_temperature[2] = {20, 20};
    s_weather_data.TemperatureForecast = s_temperature;
    s_weather_data.TemperatureForecastCount = 2;

    reset_graphics_fill_rect_calls();
    reset_graphics_draw_line_calls();
    Layer *layer = create_weather_forecast_layer((LayerBuilder){.bounds = GRect(0, 0, 144, 168)});
    update_proc(layer, (GContext *) 1);
    destroy_weather_forecast_layer(layer);
}

void test_rain_uses_the_full_height_for_the_scale_maximum(void) {
    draw_rain(50, 25);

    TEST_ASSERT_GREATER_THAN_INT(0, get_graphics_fill_rect_call_count());
    TEST_ASSERT_EQUAL_INT(0, get_graphics_fill_rect_calls()[0].rect.origin.x);
    TEST_ASSERT_EQUAL_INT(0, get_graphics_fill_rect_calls()[0].rect.origin.y);
}

void test_rain_height_is_proportional_to_the_value(void) {
    draw_rain(10, 50);

    TEST_ASSERT_GREATER_THAN_INT(0, get_graphics_fill_rect_call_count());
    TEST_ASSERT_EQUAL_INT(0, get_graphics_fill_rect_calls()[0].rect.origin.x);
    TEST_ASSERT_EQUAL_INT(DRAWABLE_HEIGHT - (DRAWABLE_HEIGHT * 10) / 50, get_graphics_fill_rect_calls()[0].rect.origin.y);
}

void test_no_rain_draws_no_area(void) {
    draw_rain(0, 0);

    TEST_ASSERT_EQUAL_INT(0, get_graphics_fill_rect_call_count());
}

// PebbleOS maps dark colors like GColorBlue to black, which is invisible in the dark theme. Gray fills are drawn as a
// checkerboard pattern, which is visible in both themes and doesn't hide the temperature line drawn on top.
static void assert_rain_visible_with_text_color(GColor text_color) {
    s_theme.WeatherTextColor = text_color;
    draw_rain(25, 50);

    TEST_ASSERT_GREATER_THAN_INT(0, get_graphics_fill_rect_call_count());
    for (int i = 0; i < get_graphics_fill_rect_call_count(); i++) {
        TEST_ASSERT_EQUAL_HEX8(GColorLightGray.argb, get_graphics_fill_rect_calls()[i].fill_color.argb);
    }
    TEST_ASSERT_GREATER_THAN_INT(0, get_graphics_draw_line_call_count());
    for (int i = 0; i < get_graphics_draw_line_call_count(); i++) {
        const GraphicsDrawLineCall *line = &get_graphics_draw_line_calls()[i];
        const bool is_axis_tick = line->p0.y == 168;
        if (!is_axis_tick) {
            TEST_ASSERT_EQUAL_HEX8(text_color.argb, line->stroke_color.argb);
        }
    }
}

void test_rain_is_visible_in_dark_theme(void) {
    assert_rain_visible_with_text_color(GColorWhite);
}

void test_rain_is_visible_in_light_theme(void) {
    assert_rain_visible_with_text_color(GColorBlack);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_rain_uses_the_full_height_for_the_scale_maximum);
    RUN_TEST(test_rain_height_is_proportional_to_the_value);
    RUN_TEST(test_no_rain_draws_no_area);
    RUN_TEST(test_rain_is_visible_in_dark_theme);
    RUN_TEST(test_rain_is_visible_in_light_theme);
    return UNITY_END();
}

#include "widget_table.h"
#include "layer/battery_bar.h"
#include "layer/complication.h"
#include "layer/date.h"
#include "layer/heartrate.h"
#include "layer/stepcount.h"
#include "layer/steps_or_heartrate.h"
#include "layer/time.h"
#include "layer/weather.h"
#include "layer/weather_forecast.h"

const WidgetDescriptor WIDGET_TABLE[WIDGET_COUNT] = {
    [WIDGET_WEATHER] = {create_weather_layer, destroy_weather_layer, .x = 0, .width_margin = 3},
    [WIDGET_DATE] = {create_date_layer, destroy_date_layer, .x = 0, .width_margin = 3},
    [WIDGET_TIME] = {create_time_layer, destroy_time_layer, .x = 0, .width_margin = 3},
    [WIDGET_STEPCOUNT] = {create_stepcount_layer, destroy_stepcount_layer, .x = 0, .width_margin = 3},
    [WIDGET_BATTERY_BAR] = {create_battery_bar_layer, destroy_battery_bar_layer, .x = 7, .width_margin = 10},
    [WIDGET_HEARTRATE] = {create_heartrate_layer, destroy_heartrate_layer, .x = 0, .width_margin = 3},
    [WIDGET_WEATHER_FORECAST] = {
        create_weather_forecast_layer, destroy_weather_forecast_layer, .x = 3, .width_margin = 6
    },
    [WIDGET_COMPLICATION] = {create_complication_layer, destroy_complication_layer, .x = 0, .width_margin = 3},
    [WIDGET_STEPS_OR_HEARTRATE] = {
        create_steps_or_heartrate_layer, destroy_steps_or_heartrate_layer, .x = 0, .width_margin = 3
    },
};

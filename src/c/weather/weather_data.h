#pragma once

#include <pebble.h>

#define WEATHER_FORECAST_MAX_POINTS 100

// All temperatures are in tenths of a degree Celsius
typedef struct WeatherData {
    int CurrentTemperature;
    int MaxTemperature;
    int MinTemperature;
    int RainNextHourMmX10; // millimeters * 10
    int RainPopPercent; // 0..100
    time_t ForecastStartTimestamp;
    int TemperatureForecastCount;
    int TemperatureForecast[WEATHER_FORECAST_MAX_POINTS];
    int RainForecastMmX10Count;
    int RainForecastMmX10[WEATHER_FORECAST_MAX_POINTS];
    bool is_dirty;
    char CurrentConditions[48];
} WeatherData;

WeatherData *weather_get_data();

void weather_init_data();

void weather_check_and_request_update();

// start requesting weather updates periodically, if the layout contains any weather widget
void weather_start_updates();

// stop the periodic weather updates
void weather_stop_updates();

void weather_tick_update();

// temperature in tenths of a degree Celsius for the current time, from the forecast if it is newer than the received current temperature
int weather_get_current_temp(const WeatherData *data);

void deinit_weather_data();

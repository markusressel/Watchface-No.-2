#pragma once

#include <pebble.h>
#include "../../ui/layer_factory.h"
#include "../../settings/persist_keys.h"

// Persistent storage key
#define WEATHER_DATA_KEY PERSIST_KEY_WEATHER_DATA
#define WEATHER_FORECAST_MAX_POINTS 100

typedef struct WeatherData {
    int CurrentTemperature;
    int MaxTemperature;
    int MinTemperature;
    int RainNextHourMmX10; // millimeters * 10
    int RainPopPercent; // 0..100
    time_t ForecastStartTimestamp;
    int TemperatureForecastCount;
    int *TemperatureForecast;
    int RainForecastMmX10Count;
    int *RainForecastMmX10;
    bool is_temp_forecast_dynamic_alloc;
    bool is_rain_forecast_dynamic_alloc;
    bool is_dirty;
    char CurrentConditions[48];
} WeatherData;

WeatherData *weather_get_data();

void weather_init_data();

void weather_check_and_request_update();

void weather_request_update();

// start requesting weather updates periodically, if the layout contains any weather widget
void weather_start_updates();

// stop the periodic weather updates
void weather_stop_updates();

void weather_tick_update();

// update all weather layer instances (backward compatible wrapper)
void update_weather();

// create the layer (returns the created layer)
Layer *create_weather_layer(LayerBuilder builder);

// destroy the layer
void destroy_weather_layer(Layer * layer);

void deinit_weather_data();
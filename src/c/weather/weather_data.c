#include <pebble.h>
#include "weather_data.h"
#include "../app_messaging/app_messaging.h"
#include "../settings/clay_settings.h"
#include "../settings/persist_keys.h"
#include "../system/phone_connection.h"
#include "../ui/layer/weather.h"
#include "../ui/layer/weather_forecast.h"

// Persistent storage key
#define WEATHER_DATA_KEY PERSIST_KEY_WEATHER_DATA
// Forecast values that fit into the 256 bytes of a persistent storage key
#define FORECAST_VALUES_PER_KEY 64

static WeatherData s_weather_data;

static const uint16_t WEATHER_DATA_PERSIST_VERSION = 4;

typedef struct PersistedWeatherData {
    uint16_t Version;
    int CurrentTemperature;
    int MaxTemperature;
    int MinTemperature;
    int RainNextHourMmX10;
    int RainPopPercent;
    time_t ForecastStartTimestamp;
    int TemperatureForecastCount;
    int RainForecastMmX10Count;
    char CurrentConditions[48];
} PersistedWeatherData;

static int clamp_forecast_count(const int value) {
    if (value < 0) {
        return 0;
    }
    if (value > WEATHER_FORECAST_MAX_POINTS) {
        return WEATHER_FORECAST_MAX_POINTS;
    }
    return value;
}

static AppTimer *s_update_timer = NULL;

static bool s_weather_data_initialized = false;

static bool is_weather_widget_active() {
    return clay_layout_contains(WIDGET_WEATHER) || clay_layout_contains(WIDGET_WEATHER_FORECAST);
}

static void load_forecast(const uint32_t first_key, const uint32_t second_key, int *values, const int count) {
    if (count <= 0) {
        return;
    }
    if (count <= FORECAST_VALUES_PER_KEY) {
        persist_read_data(first_key, values, count * sizeof(int));
        return;
    }
    const int remaining_count = count - FORECAST_VALUES_PER_KEY;
    persist_read_data(first_key, values, FORECAST_VALUES_PER_KEY * sizeof(int));
    persist_read_data(second_key, values + FORECAST_VALUES_PER_KEY, remaining_count * sizeof(int));
}

static void save_forecast(const uint32_t first_key, const uint32_t second_key, const int *values, const int count) {
    if (count <= 0) {
        return;
    }
    if (count <= FORECAST_VALUES_PER_KEY) {
        persist_write_data(first_key, values, count * sizeof(int));
        return;
    }
    const int remaining_count = count - FORECAST_VALUES_PER_KEY;
    persist_write_data(first_key, values, FORECAST_VALUES_PER_KEY * sizeof(int));
    persist_write_data(second_key, values + FORECAST_VALUES_PER_KEY, remaining_count * sizeof(int));
}

static void restore_saved_weather_data() {
    if (s_weather_data_initialized) {
        return;
    }

    if (!persist_exists(WEATHER_DATA_KEY)) {
        s_weather_data_initialized = true;
        return;
    }

    PersistedWeatherData persisted = {0};
    const int bytes = persist_read_data(WEATHER_DATA_KEY, &persisted, sizeof(persisted));
    if (bytes != sizeof(persisted) || persisted.Version != WEATHER_DATA_PERSIST_VERSION) {
        s_weather_data_initialized = true;
        return;
    }

    s_weather_data.CurrentTemperature = persisted.CurrentTemperature;
    s_weather_data.MaxTemperature = persisted.MaxTemperature;
    s_weather_data.MinTemperature = persisted.MinTemperature;
    s_weather_data.RainNextHourMmX10 = persisted.RainNextHourMmX10;
    s_weather_data.RainPopPercent = persisted.RainPopPercent;
    s_weather_data.ForecastStartTimestamp = persisted.ForecastStartTimestamp;

    s_weather_data.TemperatureForecastCount = clamp_forecast_count(persisted.TemperatureForecastCount);
    s_weather_data.RainForecastMmX10Count = clamp_forecast_count(persisted.RainForecastMmX10Count);

    load_forecast(
        PERSIST_KEY_WEATHER_FORECAST_TEMP_0, PERSIST_KEY_WEATHER_FORECAST_TEMP_1,
        s_weather_data.TemperatureForecast, s_weather_data.TemperatureForecastCount
    );
    load_forecast(
        PERSIST_KEY_WEATHER_FORECAST_RAIN_0, PERSIST_KEY_WEATHER_FORECAST_RAIN_1,
        s_weather_data.RainForecastMmX10, s_weather_data.RainForecastMmX10Count
    );

    strncpy(s_weather_data.CurrentConditions, persisted.CurrentConditions, sizeof(s_weather_data.CurrentConditions) - 1);
    s_weather_data.CurrentConditions[sizeof(s_weather_data.CurrentConditions) - 1] = '\0';
    s_weather_data.is_dirty = false;
    s_weather_data_initialized = true;
}

// Expired data is not cleared here, but in weather_tick_update(), which also requests new data.
WeatherData *weather_get_data() {
    if (is_weather_widget_active()) {
        restore_saved_weather_data();
    }

    return &s_weather_data;
}

// The data is expired when the time shown by the forecast is over. Only valid if there is any data.
static bool is_weather_data_expired() {
    const int preview_seconds = clay_get_settings()->SliderWeatherForecastPreviewHoursCount * SECONDS_PER_HOUR;
    return time(NULL) > s_weather_data.ForecastStartTimestamp + preview_seconds;
}

static int update_interval_minutes() {
    const int interval_mins = clay_get_settings()->WeatherUpdateIntervalMinutes;
    return interval_mins > 0 ? interval_mins : 15;
}

static void weather_delete_persisted_data() {
    if (!persist_exists(WEATHER_DATA_KEY)) {
        return;
    }
    APP_LOG(APP_LOG_LEVEL_DEBUG, "deleting persisted weather data");
    persist_delete(WEATHER_DATA_KEY);
    persist_delete(PERSIST_KEY_WEATHER_FORECAST_TEMP_0);
    persist_delete(PERSIST_KEY_WEATHER_FORECAST_TEMP_1);
    persist_delete(PERSIST_KEY_WEATHER_FORECAST_RAIN_0);
    persist_delete(PERSIST_KEY_WEATHER_FORECAST_RAIN_1);
}

static void weather_clear_data() {
    memset(&s_weather_data, 0, sizeof(WeatherData));
    weather_delete_persisted_data();
    update_weather();
    update_weather_forecast();
}

void weather_init_data() {
    if (!is_weather_widget_active()) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Weather init skipped: no weather widget active.");
        return;
    }

    restore_saved_weather_data();

    if (s_weather_data.ForecastStartTimestamp > 0) {
        if (clay_get_settings()->WeatherUseSimulation) {
            APP_LOG(APP_LOG_LEVEL_DEBUG, "skipping weather data initialization in simulation mode");
            return;
        }
        if (is_weather_data_expired()) {
            APP_LOG(APP_LOG_LEVEL_INFO, "Restored weather data is expired. Clearing.");
            weather_clear_data();
        }
    }
}

static void weather_request_update() {
    if (!is_weather_widget_active()) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Skipping weather update request: no weather widget active.");
        return;
    }

    if (!phone_connection_is_connected()) {
        APP_LOG(APP_LOG_LEVEL_INFO, "Skipping weather update: Phone not connected.");
        return;
    }

    APP_LOG(APP_LOG_LEVEL_INFO, "Requesting weather update from the phone...");
    app_messaging_request_weather();
}

void weather_check_and_request_update() {
    if (!is_weather_widget_active()) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Skipping weather update check: no weather widget active.");
        return;
    }

    if (!phone_connection_is_connected()) {
        APP_LOG(APP_LOG_LEVEL_INFO, "Skipping weather update check: Phone not connected.");
        return;
    }

    // 1. If we don't have any data at all, request it.
    if (s_weather_data.ForecastStartTimestamp <= 0) {
        APP_LOG(APP_LOG_LEVEL_INFO, "No weather data available on launch. Requesting update.");
        weather_request_update();
        return;
    }

    // 2. If the data is expired, clear and request it.
    if (is_weather_data_expired()) {
        APP_LOG(APP_LOG_LEVEL_INFO, "Restored weather data is expired. Fetching new.");
        weather_clear_data();
        weather_request_update();
        return;
    }

    // 3. If the data is older than the threshold, request it (without clearing, so we still show old data).
    const int interval_mins = update_interval_minutes();
    const time_t threshold_time = s_weather_data.ForecastStartTimestamp + (interval_mins * 60);
    if (time(NULL) > threshold_time) {
        APP_LOG(APP_LOG_LEVEL_INFO, "Restored weather data is older than threshold. Requesting update.");
        weather_request_update();
        return;
    }

    APP_LOG(APP_LOG_LEVEL_DEBUG, "Weather data is fresh (age: %ld mins, threshold: %d mins). Skipping update.",
            (long)((time(NULL) - s_weather_data.ForecastStartTimestamp) / 60), interval_mins);
}

void weather_tick_update() {
    if (s_weather_data.ForecastStartTimestamp <= 0) {
        return;
    }

    if (clay_get_settings()->WeatherUseSimulation) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "ignoring expired weather data in simulation mode");
        update_weather();
        return;
    }
    if (is_weather_data_expired()) {
        // Without data the following ticks return early, so this requests new data only once.
        // If the phone doesn't answer, the scheduled updates continue to ask for it.
        APP_LOG(APP_LOG_LEVEL_INFO, "Weather data expired. Clearing and requesting new data.");
        weather_clear_data();
        weather_request_update();
    } else {
        update_weather();
    }
}

static void save_current_weather_data(WeatherData *weather_data) {
    APP_LOG(APP_LOG_LEVEL_DEBUG, "saving current weather data: %p (dirty=%d)", weather_data, weather_data ? weather_data->is_dirty : 0);

    if (clay_get_settings()->WeatherUseSimulation) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "skipping saving weather data in simulation mode");
        return;
    }

    if (weather_data == NULL || weather_data->ForecastStartTimestamp <= 0) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "weather data is NULL or empty, deleting persisted data");
        weather_delete_persisted_data();
        return;
    }

    if (!weather_data->is_dirty) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "weather data not dirty, skipping save");
        return;
    }

    // PersistedWeatherData is too big to be allocated on the stack (will likely result in stackoverflow), so we use malloc here to allocate it on the heap instead
    PersistedWeatherData *persisted = malloc(sizeof(PersistedWeatherData));
    if (persisted == NULL) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to allocate memory for persisted weather data");
        return;
    }
    memset(persisted, 0, sizeof(PersistedWeatherData));

    persisted->Version = WEATHER_DATA_PERSIST_VERSION;
    persisted->CurrentTemperature = weather_data->CurrentTemperature;
    persisted->MaxTemperature = weather_data->MaxTemperature;
    persisted->MinTemperature = weather_data->MinTemperature;
    persisted->RainNextHourMmX10 = weather_data->RainNextHourMmX10;
    persisted->RainPopPercent = weather_data->RainPopPercent;
    persisted->ForecastStartTimestamp = weather_data->ForecastStartTimestamp;
    persisted->TemperatureForecastCount = clamp_forecast_count(weather_data->TemperatureForecastCount);
    persisted->RainForecastMmX10Count = clamp_forecast_count(weather_data->RainForecastMmX10Count);

    strncpy(persisted->CurrentConditions, weather_data->CurrentConditions, sizeof(persisted->CurrentConditions) - 1);
    persisted->CurrentConditions[sizeof(persisted->CurrentConditions) - 1] = '\0';

    persist_write_data(WEATHER_DATA_KEY, persisted, sizeof(PersistedWeatherData));

    APP_LOG(APP_LOG_LEVEL_DEBUG, "Saving forecast arrays in fragmented chunks");

    save_forecast(
        PERSIST_KEY_WEATHER_FORECAST_TEMP_0, PERSIST_KEY_WEATHER_FORECAST_TEMP_1,
        weather_data->TemperatureForecast, persisted->TemperatureForecastCount
    );
    save_forecast(
        PERSIST_KEY_WEATHER_FORECAST_RAIN_0, PERSIST_KEY_WEATHER_FORECAST_RAIN_1,
        weather_data->RainForecastMmX10, persisted->RainForecastMmX10Count
    );

    free(persisted);
    weather_data->is_dirty = false;
    APP_LOG(APP_LOG_LEVEL_DEBUG, "saved fragmented weather data");
}

static void cancel_update_timer() {
    if (s_update_timer != NULL) {
        // cancel weather update timer
        app_timer_cancel(s_update_timer);
        s_update_timer = NULL;
    }
}

static void schedule_next_update(const int interval, AppTimerCallback callback) {
    cancel_update_timer();
    s_update_timer = app_timer_register(interval, callback, NULL);
}

/**
 * The API updates every +/15 minutes, so we schedule a weather update request for
 * 1 minute past the next 15-minute interval (to make sure we request new data 100% after the previous request).
 * @return
 */
static int compute_next_weather_update_request_ms() {
    const int interval_mins = update_interval_minutes();
    const time_t now = time(NULL);
    const struct tm *time_now = localtime(&now);

    // Create a tm struct for the start of the current day
    struct tm day_start_tm = *time_now;
    day_start_tm.tm_hour = 0;
    day_start_tm.tm_min = 0;
    day_start_tm.tm_sec = 0;

    const time_t day_start = mktime(&day_start_tm);
    const int seconds_since_day_start = now - day_start;
    const int interval_secs = interval_mins * 60;

    // We want the next update at (k * interval_secs + 60) seconds since day start
    int next_boundary_secs = ((seconds_since_day_start / interval_secs) + 1) * interval_secs + 60;

    // Check if we are still before the 1-minute mark of the current interval
    const int current_interval_boundary_secs = (seconds_since_day_start / interval_secs) * interval_secs + 60;
    if (seconds_since_day_start < current_interval_boundary_secs) {
        next_boundary_secs = current_interval_boundary_secs;
    }

    const int seconds_to_wait = next_boundary_secs - seconds_since_day_start;

    return seconds_to_wait * 1000;
}

static void on_scheduled_update_triggered(void *data) {
    APP_LOG(APP_LOG_LEVEL_DEBUG, "scheduled weather update triggered!");

    // The timer has fired, so the handle is now dead.
    s_update_timer = NULL;

    // send AppMessage to trigger weather update via JS
    weather_request_update();

    //Register next execution
    const int next_request_ms = compute_next_weather_update_request_ms();
    schedule_next_update(next_request_ms, on_scheduled_update_triggered);
}

void weather_start_updates() {
    if (!is_weather_widget_active()) {
        return;
    }
    schedule_next_update(compute_next_weather_update_request_ms(), on_scheduled_update_triggered);
}

void weather_stop_updates() {
    cancel_update_timer();
}

int weather_get_current_temp(const WeatherData *data) {
    if (data == NULL) {
        return 0;
    }

    if (data->ForecastStartTimestamp <= 0 || data->TemperatureForecastCount <= 0) {
        return data->CurrentTemperature;
    }

    const time_t now = time(NULL);
    const int interval = 15 * 60; // 15 minutes

    // Calculate how many intervals have passed since the forecast started
    int seconds_since_start = (int) (now - data->ForecastStartTimestamp);

    // If we are before the forecast start, just return the received current temp
    if (seconds_since_start < 0) {
        return data->CurrentTemperature;
    }

    // Find the closest forecast index
    int index = (seconds_since_start + (interval / 2)) / interval;

    // Only switch to forecast data if we are closer to a later forecast entry (index > 0)
    // than to the start time/current temp.
    if (index <= 0) {
        return data->CurrentTemperature;
    }

    if (index >= data->TemperatureForecastCount) {
        return data->TemperatureForecast[data->TemperatureForecastCount - 1];
    }

    return data->TemperatureForecast[index];
}

void deinit_weather_data() {
    if (!s_weather_data_initialized) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "deinit_weather_data: skipping save (not initialized)");
        return;
    }

    save_current_weather_data(&s_weather_data);
}

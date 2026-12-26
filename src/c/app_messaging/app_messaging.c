#include <pebble.h>
#include <string.h>
#include "app_messaging.h"
#include "../main.h"
#include "forecast_series.h"
#include "../ui/layer/weather.h"
#include "../settings/clay_settings.h"
#include "../ui/watch_layout.h"
#include "../ui/layer/weather_forecast.h"

// Requests for the phone. The outbox can only hold a single message, so requests are collected here, sent together in one
// message and kept until the phone has acknowledged them. The phone also acknowledges messages that arrive before its
// JavaScript runs, which are lost. So requests are remembered until they are answered, and repeated when the phone
// reports that it is ready.
typedef enum PhoneRequest {
    PHONE_REQUEST_APP_READY = 1 << 0,
    PHONE_REQUEST_SETTINGS = 1 << 1,
    PHONE_REQUEST_WEATHER = 1 << 2,
} PhoneRequest;

#define RETRY_DELAY_MIN_MS 1000
#define RETRY_DELAY_MAX_MS (60 * 1000)
// A weather request that isn't answered within this time is considered lost
#define WEATHER_ANSWER_TIMEOUT_S 60

static uint8_t s_pending_requests = 0;
static uint8_t s_in_flight_requests = 0;
static uint8_t s_unanswered_requests = 0;
static time_t s_weather_request_time = 0;
static AppTimer *s_retry_timer = NULL;
static uint32_t s_retry_delay_ms = RETRY_DELAY_MIN_MS;

static void send_pending_requests();

// Ask the system instead of phone_connection, whose state is only valid once the window is loaded
static bool is_phone_connected() {
    return connection_service_peek_pebble_app_connection();
}

static void cancel_retry_timer() {
    if (s_retry_timer != NULL) {
        app_timer_cancel(s_retry_timer);
        s_retry_timer = NULL;
    }
}

static void on_retry_timer(void *data) {
    s_retry_timer = NULL;
    send_pending_requests();
}

/**
 * Try again later, with a delay that doubles after every failure (PebbleKit JS may not be ready yet).
 * Gives up when the maximum delay is reached, since every attempt costs battery. The requests are repeated when the phone
 * reports that it is ready, and the settings are also requested at the next launch.
 * While the phone is disconnected all requests are kept without a timer, see app_messaging_connection_changed().
 */
static void schedule_retry() {
    if (s_retry_timer != NULL || !is_phone_connected()) {
        return;
    }

    if (s_retry_delay_ms >= RETRY_DELAY_MAX_MS) {
        APP_LOG(APP_LOG_LEVEL_WARNING, "Phone doesn't answer, giving up");
        s_unanswered_requests |= s_pending_requests & ~PHONE_REQUEST_APP_READY;
        s_pending_requests = 0;
        s_weather_request_time = 0;
        s_retry_delay_ms = RETRY_DELAY_MIN_MS;
        return;
    }

    s_retry_timer = app_timer_register(s_retry_delay_ms, on_retry_timer, NULL);
    s_retry_delay_ms *= 2;
    if (s_retry_delay_ms > RETRY_DELAY_MAX_MS) {
        s_retry_delay_ms = RETRY_DELAY_MAX_MS;
    }
}

static void send_pending_requests() {
    if (!s_pending_requests || s_in_flight_requests) {
        // If a message is in flight, the outbox callbacks continue with the pending requests
        return;
    }
    if (!is_phone_connected()) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Phone not connected, sending requests after the reconnect");
        return;
    }

    DictionaryIterator *iter = NULL;
    AppMessageResult result = app_message_outbox_begin(&iter);
    if (result != APP_MSG_OK || iter == NULL) {
        APP_LOG(APP_LOG_LEVEL_WARNING, "Error preparing the outbox: %d", (int) result);
        schedule_retry();
        return;
    }

    if (s_pending_requests & PHONE_REQUEST_APP_READY) {
        dict_write_uint8(iter, MESSAGE_KEY_AppReady, 1);
    }
    if (s_pending_requests & PHONE_REQUEST_SETTINGS) {
        dict_write_uint8(iter, MESSAGE_KEY_RequestSettings, 1);
    }
    if (s_pending_requests & PHONE_REQUEST_WEATHER) {
        dict_write_uint8(iter, MESSAGE_KEY_RequestWeatherData, 1);
    }
    dict_write_end(iter);

    result = app_message_outbox_send();
    if (result != APP_MSG_OK) {
        APP_LOG(APP_LOG_LEVEL_WARNING, "Error sending the outbox: %d", (int) result);
        schedule_retry();
        return;
    }

    s_in_flight_requests = s_pending_requests;
    s_pending_requests = 0;
    cancel_retry_timer();
}

void app_messaging_connection_changed(const bool connected) {
    s_retry_delay_ms = RETRY_DELAY_MIN_MS;
    if (connected) {
        send_pending_requests();
    } else {
        cancel_retry_timer();
        // The answers may have been lost with the connection
        s_pending_requests |= s_unanswered_requests;
        s_unanswered_requests = 0;
    }
}

static void request_from_phone(const uint8_t requests) {
    s_pending_requests |= requests & ~s_in_flight_requests;
    send_pending_requests();
}

void app_messaging_send_app_ready() {
    request_from_phone(PHONE_REQUEST_APP_READY);
}

void app_messaging_send_app_ready_and_request_settings() {
    request_from_phone(PHONE_REQUEST_APP_READY | PHONE_REQUEST_SETTINGS);
}

void app_messaging_request_weather() {
    // Every reload of the layout asks for missing weather data, but the phone needs some time to get it
    const time_t age = time(NULL) - s_weather_request_time;
    if ((s_unanswered_requests & PHONE_REQUEST_WEATHER) && age >= 0 && age < WEATHER_ANSWER_TIMEOUT_S) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Weather has already been requested");
        return;
    }
    s_weather_request_time = time(NULL);
    request_from_phone(PHONE_REQUEST_WEATHER);
}

static void handle_phone_ready() {
    s_retry_delay_ms = RETRY_DELAY_MIN_MS;
    cancel_retry_timer();
    request_from_phone(s_unanswered_requests);
}

static int hex_to_int(const char *hex_str) {
    if (hex_str == NULL) return 0;
    if (hex_str[0] == '0' && (hex_str[1] == 'x' || hex_str[1] == 'X')) {
        hex_str += 2;
    }
    int result = 0;
    while (*hex_str) {
        char c = *hex_str++;
        int val = 0;
        if (c >= '0' && c <= '9') val = c - '0';
        else if (c >= 'a' && c <= 'f') val = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') val = c - 'A' + 10;
        else break;
        result = (result << 4) | val;
    }
    return result;
}

static int tuple_to_int(const Tuple *tuple) {
    if (tuple == NULL) {
        return 0;
    }

    if (tuple->type == TUPLE_CSTRING) {
        // Handle both decimal and hex strings
        const char *str = tuple->value->cstring;
        if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
            return hex_to_int(str);
        }
        return atoi(str);
    }

    return tuple->value->int32;
}

// For settings stored as uint8_t: saturates instead of wrapping, so that clay_sanitize_settings() can detect and
// correct values out of range.
static uint8_t tuple_to_uint8(const Tuple *tuple) {
    const int value = tuple_to_int(tuple);
    if (value < 0) {
        return 0;
    }
    return value > UINT8_MAX ? UINT8_MAX : value;
}

static void apply_cstring_setting_from_tuple(const Tuple *tuple, char *destination, size_t destination_size) {
    if (!tuple || destination_size == 0) return;
    const char *value = tuple->value->cstring;
    if (!value) {
        destination[0] = '\0';
        return;
    }
    strncpy(destination, value, destination_size - 1);
    destination[destination_size - 1] = '\0';
}

static int parse_forecast_tuple_to_array(const Tuple *tuple, int *destination, const int max_values) {
    if (!tuple || tuple->type != TUPLE_CSTRING || !destination || max_values <= 0) {
        return 0;
    }

    const char *value = tuple->value->cstring;
    if (!value) {
        return 0;
    }

    const size_t capacity = tuple->length > 0 ? tuple->length : (strlen(value) + 1);
    return forecast_parse_int_series(value, capacity, destination, max_values);
}

static void process_weather_data(
    Tuple *temp_cur_tuple,
    Tuple *temp_min_tuple,
    Tuple *temp_max_tuple,
    Tuple *condition_tuple,
    Tuple *rain_next_hour_tuple,
    Tuple *rain_pop_percent_tuple,
    Tuple *temp_forecast_encoded_tuple,
    Tuple *rain_forecast_encoded_tuple,
    Tuple *forecast_start_ts_tuple
) {
    weather_init_data(); // Ensure initialized flag is set if it wasn't already
    WeatherData *weatherData = weather_get_data();

    weatherData->CurrentTemperature = tuple_to_int(temp_cur_tuple);
    weatherData->MinTemperature = tuple_to_int(temp_min_tuple);
    weatherData->MaxTemperature = tuple_to_int(temp_max_tuple);
    if (forecast_start_ts_tuple) {
        weatherData->ForecastStartTimestamp = (time_t) tuple_to_int(forecast_start_ts_tuple);
    }

    if (condition_tuple->type == TUPLE_CSTRING) {
        strncpy(
            weatherData->CurrentConditions,
            condition_tuple->value->cstring,
            sizeof(weatherData->CurrentConditions) - 1
        );
        weatherData->CurrentConditions[sizeof(weatherData->CurrentConditions) - 1] = '\0';
    } else {
        weatherData->CurrentConditions[0] = '\0';
    }

    if (rain_next_hour_tuple) {
        weatherData->RainNextHourMmX10 = tuple_to_int(rain_next_hour_tuple);
    }
    if (rain_pop_percent_tuple) {
        weatherData->RainPopPercent = tuple_to_int(rain_pop_percent_tuple);
    }

    // The count is 0 if the message contains no forecast
    weatherData->TemperatureForecastCount = parse_forecast_tuple_to_array(
        temp_forecast_encoded_tuple, weatherData->TemperatureForecast, WEATHER_FORECAST_MAX_POINTS
    );
    weatherData->RainForecastMmX10Count = parse_forecast_tuple_to_array(
        rain_forecast_encoded_tuple, weatherData->RainForecastMmX10, WEATHER_FORECAST_MAX_POINTS
    );

    APP_LOG(
        APP_LOG_LEVEL_DEBUG,
        "weather rain update: next_1h=%d.%dmm pop=%d%%",
        weatherData->RainNextHourMmX10 / 10,
        weatherData->RainNextHourMmX10 % 10,
        weatherData->RainPopPercent
    );
    APP_LOG(
        APP_LOG_LEVEL_DEBUG,
        "weather forecast points: temp=%d rain=%d",
        weatherData->TemperatureForecastCount,
        weatherData->RainForecastMmX10Count
    );

    weatherData->is_dirty = true;
    update_weather();
    update_weather_forecast();
}

static bool is_weather_key(uint32_t key) {
    return (key == MESSAGE_KEY_WEATHER_TEMPERATURE_CURRENT ||
            key == MESSAGE_KEY_WEATHER_TEMPERATURE_MIN ||
            key == MESSAGE_KEY_WEATHER_TEMPERATURE_MAX ||
            key == MESSAGE_KEY_WEATHER_CONDITION ||
            key == MESSAGE_KEY_WEATHER_RAIN_NEXT_HOUR_MM_X10 ||
            key == MESSAGE_KEY_WEATHER_RAIN_POP_PERCENT ||
            key == MESSAGE_KEY_WEATHER_TEMP_FORECAST_ENCODED ||
            key == MESSAGE_KEY_WEATHER_RAIN_FORECAST_MM_X10_ENCODED ||
            key == MESSAGE_KEY_WEATHER_FORECAST_START_TS);
}

static void handle_weather_message(DictionaryIterator *iterator) {
    Tuple *temp_cur_tuple = NULL;
    Tuple *temp_min_tuple = NULL;
    Tuple *temp_max_tuple = NULL;
    Tuple *condition_tuple = NULL;
    Tuple *rain_next_hour_tuple = NULL;
    Tuple *rain_pop_percent_tuple = NULL;
    Tuple *temp_forecast_encoded_tuple = NULL;
    Tuple *rain_forecast_encoded_tuple = NULL;
    Tuple *forecast_start_ts_tuple = NULL;

    for (Tuple *t = dict_read_first(iterator); t != NULL; t = dict_read_next(iterator)) {
        uint32_t key = t->key;

        if (key == MESSAGE_KEY_WEATHER_TEMPERATURE_CURRENT) {
            temp_cur_tuple = t;
        } else if (key == MESSAGE_KEY_WEATHER_TEMPERATURE_MIN) {
            temp_min_tuple = t;
        } else if (key == MESSAGE_KEY_WEATHER_TEMPERATURE_MAX) {
            temp_max_tuple = t;
        } else if (key == MESSAGE_KEY_WEATHER_CONDITION) {
            condition_tuple = t;
        } else if (key == MESSAGE_KEY_WEATHER_RAIN_NEXT_HOUR_MM_X10) {
            rain_next_hour_tuple = t;
        } else if (key == MESSAGE_KEY_WEATHER_RAIN_POP_PERCENT) {
            rain_pop_percent_tuple = t;
        } else if (key == MESSAGE_KEY_WEATHER_TEMP_FORECAST_ENCODED) {
            temp_forecast_encoded_tuple = t;
        } else if (key == MESSAGE_KEY_WEATHER_RAIN_FORECAST_MM_X10_ENCODED) {
            rain_forecast_encoded_tuple = t;
        } else if (key == MESSAGE_KEY_WEATHER_FORECAST_START_TS) {
            forecast_start_ts_tuple = t;
        }
    }

    if (temp_cur_tuple && temp_min_tuple && temp_max_tuple && condition_tuple) {
        process_weather_data(
            temp_cur_tuple,
            temp_min_tuple,
            temp_max_tuple,
            condition_tuple,
            rain_next_hour_tuple,
            rain_pop_percent_tuple,
            temp_forecast_encoded_tuple,
            rain_forecast_encoded_tuple,
            forecast_start_ts_tuple
        );
    }
}

static void handle_settings_message(DictionaryIterator *iterator) {
    ClaySettings *settings = clay_get_settings();
    bool has_settings_update = false;

    for (Tuple *t = dict_read_first(iterator); t != NULL; t = dict_read_next(iterator)) {
        uint32_t key = t->key;

        if (key == MESSAGE_KEY_Theme) {
            apply_cstring_setting_from_tuple(t, settings->ThemeValue, sizeof(settings->ThemeValue));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_BackgroundColor) {
            settings->BackgroundColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_TimeTextColor) {
            settings->TimeTextColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_DateTextColor) {
            settings->DateTextColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeekdayTextColor) {
            settings->WeekdayTextColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_DateSeparatorColor) {
            settings->DateSeparatorColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_BatteryFrameColor) {
            settings->BatteryFrameColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_BatteryFillColor) {
            settings->BatteryFillColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_BatteryLowColor) {
            settings->BatteryLowColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherTextColor) {
            settings->WeatherTextColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherMaxTempColor) {
            settings->WeatherMaxTempColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherCurrentTempColor) {
            settings->WeatherCurrentTempColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherMinTempColor) {
            settings->WeatherMinTempColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherAxisTickColor) {
            settings->WeatherAxisTickColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherIndicatorColor) {
            settings->WeatherIndicatorColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherSeparatorColor) {
            settings->WeatherSeparatorColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        }
#if defined(PBL_COLOR)
        else if (key == MESSAGE_KEY_ForecastTempColorM10) {
            settings->ForecastTempColorM10 = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ForecastTempColor0) {
            settings->ForecastTempColor0 = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ForecastTempColor10) {
            settings->ForecastTempColor10 = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ForecastTempColor20) {
            settings->ForecastTempColor20 = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ForecastTempColor30) {
            settings->ForecastTempColor30 = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ForecastTempColor40) {
            settings->ForecastTempColor40 = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ForecastRainColor0) {
            settings->ForecastRainColor0 = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ForecastRainColor3) {
            settings->ForecastRainColor3 = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ForecastRainColor10) {
            settings->ForecastRainColor10 = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ForecastRainColor50) {
            settings->ForecastRainColor50 = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ForecastRainColor100) {
            settings->ForecastRainColor100 = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        }
#endif
        else if (key == MESSAGE_KEY_StepcountTextColor) {
            settings->StepcountTextColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_HeartrateTextColor) {
            settings->HeartrateTextColor = GColorFromHEX(tuple_to_int(t));
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherSlot1) {
            settings->WeatherSlot1 = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherSlot2) {
            settings->WeatherSlot2 = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherSlot3) {
            settings->WeatherSlot3 = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_LowBatteryThreshold) {
            settings->LowBatteryThreshold = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_BatteryWidth) {
            settings->BatteryWidth = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_SliderDigitWidth) {
            settings->DigitWidth = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_SliderDotWidth) {
            settings->DotWidth = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_SliderDotHeight) {
            settings->DotHeight = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_SliderDotHorizontalGap) {
            settings->DotHorizontalGap = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_SliderDotVerticalGap) {
            settings->DotVerticalGap = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ToggleDotAutoScale) {
            settings->DotAutoScale = (tuple_to_int(t) == 1);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_SliderDotScaleFactorPercent) {
            settings->DotScaleFactor = (float) tuple_to_int(t) / 100.0f;
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ShowYear) {
            settings->ShowYear = (tuple_to_int(t) == 1);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ShowSeconds) {
            settings->ShowSeconds = (tuple_to_int(t) == 1);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_ShowWeekdayAbbreviation) {
            settings->ShowWeekdayAbbreviation = (tuple_to_int(t) == 1);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeekdayAbbreviationUppercase) {
            settings->WeekdayAbbreviationUppercase = (tuple_to_int(t) == 1);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_DateZeroPadding) {
            settings->DateZeroPadding = (tuple_to_int(t) == 1);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherUseSimulation) {
            settings->WeatherUseSimulation = (tuple_to_int(t) == 1);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherUseApparentTemp) {
            settings->WeatherUseApparentTemp = (tuple_to_int(t) == 1);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_SliderWeatherForecastPreviewHoursCount) {
            settings->SliderWeatherForecastPreviewHoursCount = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_WeatherUpdateIntervalMinutes) {
            settings->WeatherUpdateIntervalMinutes = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_Row0Widget) {
            settings->Row0Widget = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_Row1Widget) {
            settings->Row1Widget = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_Row2Widget) {
            settings->Row2Widget = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_Row3Widget) {
            settings->Row3Widget = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_Row4Widget) {
            settings->Row4Widget = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_Row5Widget) {
            settings->Row5Widget = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_Row6Widget) {
            settings->Row6Widget = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_LayoutRowCount) {
            settings->LayoutRowCount = tuple_to_uint8(t);
            has_settings_update = true;
        } else if (key == MESSAGE_KEY_SliderTimeRowRatioPercent) {
            settings->TimeRowRatio = (float) tuple_to_int(t) / 100.0f;
            has_settings_update = true;
        }
    }

    if (has_settings_update) {
        s_unanswered_requests &= ~PHONE_REQUEST_SETTINGS;
        clay_sanitize_settings(settings);
        settings->InitialSyncDone = true;
        clay_log_settings_debug("received settings update", settings);
        clay_save_settings(settings);
        main_reload_layout(settings, main_get_window());
    }
}

static void inbox_received_callback(DictionaryIterator *iterator, void *context) {
    Tuple *first = dict_read_first(iterator);
    if (first == NULL) {
        return;
    }

    if (first->key == MESSAGE_KEY_PhoneReady) {
        handle_phone_ready();
    } else if (is_weather_key(first->key)) {
        s_unanswered_requests &= ~PHONE_REQUEST_WEATHER;
        handle_weather_message(iterator);
    } else {
        handle_settings_message(iterator);
    }
}

static void inbox_dropped_callback(AppMessageResult reason, void *context) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Message dropped! %d", (int) reason);
}

static void outbox_failed_callback(DictionaryIterator *iterator, AppMessageResult reason, void *context) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Outbox send failed! %d", (int) reason);
    s_pending_requests |= s_in_flight_requests;
    s_in_flight_requests = 0;
    schedule_retry();
}

static void outbox_sent_callback(DictionaryIterator *iterator, void *context) {
    APP_LOG(APP_LOG_LEVEL_INFO, "Outbox send success!");
    s_unanswered_requests |= s_in_flight_requests & ~PHONE_REQUEST_APP_READY;
    s_in_flight_requests = 0;
    s_retry_delay_ms = RETRY_DELAY_MIN_MS;
    send_pending_requests();
}

void app_messaging_initialize() {
    // Register callbacks
    app_message_register_inbox_received(inbox_received_callback);
    app_message_register_inbox_dropped(inbox_dropped_callback);
    app_message_register_outbox_failed(outbox_failed_callback);
    app_message_register_outbox_sent(outbox_sent_callback);

    // Avoid app_message_inbox_size_maximum() to keep heap usage stable when
    // forecast layers are enabled.
    static const uint32_t k_outbox_size = 256;
    static const uint32_t k_inbox_sizes[] = {1024, 768, 512};

    AppMessageResult result = APP_MSG_INTERNAL_ERROR;
    for (unsigned int i = 0; i < sizeof(k_inbox_sizes) / sizeof(k_inbox_sizes[0]); i++) {
        result = app_message_open(k_inbox_sizes[i], k_outbox_size);
        if (result == APP_MSG_OK) {
            APP_LOG(APP_LOG_LEVEL_INFO, "app_message_open() inbox=%lu outbox=%lu", k_inbox_sizes[i], k_outbox_size);
            return;
        }
    }

    APP_LOG(APP_LOG_LEVEL_ERROR, "app_message_open() failed: %d", (int) result);
}
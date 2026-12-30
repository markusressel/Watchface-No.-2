#include <pebble.h>
#include <stddef.h>
#include <string.h>
#include "app_messaging.h"
#include "../main.h"
#include "../system/backlight.h"
#include "forecast_series.h"
#include "../ui/layer/complication.h"
#include "../ui/layer/weather.h"
#include "../weather/weather_data.h"
#include "../settings/clay_settings.h"
#include "../ui/window.h"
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
        // The settings page only offers AM/PM for the 12-hour clock
        dict_write_uint8(iter, MESSAGE_KEY_Is24hClock, clock_is_24h_style());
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
    const Tuple *temp_cur_tuple,
    const Tuple *temp_min_tuple,
    const Tuple *temp_max_tuple,
    const Tuple *condition_tuple,
    const Tuple *rain_next_hour_tuple,
    const Tuple *rain_pop_percent_tuple,
    const Tuple *temp_forecast_encoded_tuple,
    const Tuple *rain_forecast_encoded_tuple,
    const Tuple *forecast_start_ts_tuple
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
    const Tuple *temp_cur_tuple = NULL;
    const Tuple *temp_min_tuple = NULL;
    const Tuple *temp_max_tuple = NULL;
    const Tuple *condition_tuple = NULL;
    const Tuple *rain_next_hour_tuple = NULL;
    const Tuple *rain_pop_percent_tuple = NULL;
    const Tuple *temp_forecast_encoded_tuple = NULL;
    const Tuple *rain_forecast_encoded_tuple = NULL;
    const Tuple *forecast_start_ts_tuple = NULL;

    for (const Tuple *t = dict_read_first(iterator); t != NULL; t = dict_read_next(iterator)) {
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

typedef enum SettingType {
    SETTING_COLOR, // GColor, received as RGB hex value
    SETTING_UINT8,
    SETTING_UINT16,
    SETTING_PERCENT, // float, received in percent
} SettingType;

typedef struct SettingField {
    const uint32_t *key; // message keys are variables, their values are not known at compile time
    uint8_t type; // SettingType
    uint8_t offset; // of the field in ClaySettings
} SettingField;

// All settings except for Theme and the bool settings, which are bit fields without an offset
static const SettingField SETTING_FIELDS[] = {
    {&MESSAGE_KEY_BackgroundColor, SETTING_COLOR, offsetof(ClaySettings, BackgroundColor)},
    {&MESSAGE_KEY_TimeTextColor, SETTING_COLOR, offsetof(ClaySettings, TimeTextColor)},
    {&MESSAGE_KEY_DateTextColor, SETTING_COLOR, offsetof(ClaySettings, DateTextColor)},
    {&MESSAGE_KEY_WeekdayTextColor, SETTING_COLOR, offsetof(ClaySettings, WeekdayTextColor)},
    {&MESSAGE_KEY_DateSeparatorColor, SETTING_COLOR, offsetof(ClaySettings, DateSeparatorColor)},
    {&MESSAGE_KEY_BatteryFrameColor, SETTING_COLOR, offsetof(ClaySettings, BatteryFrameColor)},
    {&MESSAGE_KEY_BatteryFillColor, SETTING_COLOR, offsetof(ClaySettings, BatteryFillColor)},
    {&MESSAGE_KEY_BatteryLowColor, SETTING_COLOR, offsetof(ClaySettings, BatteryLowColor)},
    {&MESSAGE_KEY_WeatherTextColor, SETTING_COLOR, offsetof(ClaySettings, WeatherTextColor)},
    {&MESSAGE_KEY_WeatherMaxTempColor, SETTING_COLOR, offsetof(ClaySettings, WeatherMaxTempColor)},
    {&MESSAGE_KEY_WeatherCurrentTempColor, SETTING_COLOR, offsetof(ClaySettings, WeatherCurrentTempColor)},
    {&MESSAGE_KEY_WeatherMinTempColor, SETTING_COLOR, offsetof(ClaySettings, WeatherMinTempColor)},
    {&MESSAGE_KEY_WeatherAxisTickColor, SETTING_COLOR, offsetof(ClaySettings, WeatherAxisTickColor)},
    {&MESSAGE_KEY_WeatherIndicatorColor, SETTING_COLOR, offsetof(ClaySettings, WeatherIndicatorColor)},
    {&MESSAGE_KEY_WeatherSeparatorColor, SETTING_COLOR, offsetof(ClaySettings, WeatherSeparatorColor)},
#if defined(PBL_COLOR)
    {&MESSAGE_KEY_ForecastTempColorM10, SETTING_COLOR, offsetof(ClaySettings, ForecastTempColorM10)},
    {&MESSAGE_KEY_ForecastTempColor0, SETTING_COLOR, offsetof(ClaySettings, ForecastTempColor0)},
    {&MESSAGE_KEY_ForecastTempColor10, SETTING_COLOR, offsetof(ClaySettings, ForecastTempColor10)},
    {&MESSAGE_KEY_ForecastTempColor20, SETTING_COLOR, offsetof(ClaySettings, ForecastTempColor20)},
    {&MESSAGE_KEY_ForecastTempColor30, SETTING_COLOR, offsetof(ClaySettings, ForecastTempColor30)},
    {&MESSAGE_KEY_ForecastTempColor40, SETTING_COLOR, offsetof(ClaySettings, ForecastTempColor40)},
    {&MESSAGE_KEY_ForecastRainColor0, SETTING_COLOR, offsetof(ClaySettings, ForecastRainColor0)},
    {&MESSAGE_KEY_ForecastRainColor3, SETTING_COLOR, offsetof(ClaySettings, ForecastRainColor3)},
    {&MESSAGE_KEY_ForecastRainColor10, SETTING_COLOR, offsetof(ClaySettings, ForecastRainColor10)},
    {&MESSAGE_KEY_ForecastRainColor50, SETTING_COLOR, offsetof(ClaySettings, ForecastRainColor50)},
    {&MESSAGE_KEY_ForecastRainColor100, SETTING_COLOR, offsetof(ClaySettings, ForecastRainColor100)},
#endif
    {&MESSAGE_KEY_StepcountTextColor, SETTING_COLOR, offsetof(ClaySettings, StepcountTextColor)},
    {&MESSAGE_KEY_HeartrateTextColor, SETTING_COLOR, offsetof(ClaySettings, HeartrateTextColor)},
    {&MESSAGE_KEY_ComplicationTextColor, SETTING_COLOR, offsetof(ClaySettings, ComplicationTextColor)},
    {&MESSAGE_KEY_WeatherSlot1, SETTING_UINT8, offsetof(ClaySettings, WeatherSlot1)},
    {&MESSAGE_KEY_WeatherSlot2, SETTING_UINT8, offsetof(ClaySettings, WeatherSlot2)},
    {&MESSAGE_KEY_WeatherSlot3, SETTING_UINT8, offsetof(ClaySettings, WeatherSlot3)},
    {&MESSAGE_KEY_LowBatteryThreshold, SETTING_UINT8, offsetof(ClaySettings, LowBatteryThreshold)},
    {&MESSAGE_KEY_BatteryWidth, SETTING_UINT8, offsetof(ClaySettings, BatteryWidth)},
    {&MESSAGE_KEY_SliderDigitWidth, SETTING_UINT8, offsetof(ClaySettings, DigitWidth)},
    {&MESSAGE_KEY_SliderDotWidth, SETTING_UINT8, offsetof(ClaySettings, DotWidth)},
    {&MESSAGE_KEY_SliderDotHeight, SETTING_UINT8, offsetof(ClaySettings, DotHeight)},
    {&MESSAGE_KEY_SliderDotHorizontalGap, SETTING_UINT8, offsetof(ClaySettings, DotHorizontalGap)},
    {&MESSAGE_KEY_SliderDotVerticalGap, SETTING_UINT8, offsetof(ClaySettings, DotVerticalGap)},
    {&MESSAGE_KEY_SliderDotScaleFactorPercent, SETTING_PERCENT, offsetof(ClaySettings, DotScaleFactor)},
    {&MESSAGE_KEY_SliderWeatherForecastPreviewHoursCount, SETTING_UINT8, offsetof(ClaySettings, SliderWeatherForecastPreviewHoursCount)},
    {&MESSAGE_KEY_WeatherUpdateIntervalMinutes, SETTING_UINT8, offsetof(ClaySettings, WeatherUpdateIntervalMinutes)},
    {&MESSAGE_KEY_Row0Widget, SETTING_UINT8, offsetof(ClaySettings, RowWidgets[0])},
    {&MESSAGE_KEY_Row1Widget, SETTING_UINT8, offsetof(ClaySettings, RowWidgets[1])},
    {&MESSAGE_KEY_Row2Widget, SETTING_UINT8, offsetof(ClaySettings, RowWidgets[2])},
    {&MESSAGE_KEY_Row3Widget, SETTING_UINT8, offsetof(ClaySettings, RowWidgets[3])},
    {&MESSAGE_KEY_Row4Widget, SETTING_UINT8, offsetof(ClaySettings, RowWidgets[4])},
    {&MESSAGE_KEY_Row5Widget, SETTING_UINT8, offsetof(ClaySettings, RowWidgets[5])},
    {&MESSAGE_KEY_Row6Widget, SETTING_UINT8, offsetof(ClaySettings, RowWidgets[6])},
    {&MESSAGE_KEY_LayoutRowCount, SETTING_UINT8, offsetof(ClaySettings, LayoutRowCount)},
    {&MESSAGE_KEY_DotRing, SETTING_UINT8, offsetof(ClaySettings, DotRings[0])},
    {&MESSAGE_KEY_DotRing2, SETTING_UINT8, offsetof(ClaySettings, DotRings[1])},
    {&MESSAGE_KEY_DotRing3, SETTING_UINT8, offsetof(ClaySettings, DotRings[2])},
    {&MESSAGE_KEY_StepGoal, SETTING_UINT16, offsetof(ClaySettings, StepGoal)},
    {&MESSAGE_KEY_DateFormat, SETTING_UINT8, offsetof(ClaySettings, DateFormat)},
    {&MESSAGE_KEY_TemperatureUnit, SETTING_UINT8, offsetof(ClaySettings, TemperatureUnit)},
    {&MESSAGE_KEY_ShowSeconds, SETTING_UINT8, offsetof(ClaySettings, ShowSeconds)},
    {&MESSAGE_KEY_TimeFont, SETTING_UINT8, offsetof(ClaySettings, TimeFont)},
    {&MESSAGE_KEY_ThemeContrast, SETTING_UINT8, offsetof(ClaySettings, ThemeContrast)},
    {&MESSAGE_KEY_ThemeIntensity, SETTING_UINT8, offsetof(ClaySettings, ThemeIntensity)},
    {&MESSAGE_KEY_SliderTimeRowRatioPercent, SETTING_PERCENT, offsetof(ClaySettings, TimeRowRatio)},
};

static bool apply_field_setting(ClaySettings *settings, const Tuple *tuple) {
    for (size_t i = 0; i < ARRAY_LENGTH(SETTING_FIELDS); i++) {
        const SettingField *field = &SETTING_FIELDS[i];
        if (*field->key != tuple->key) {
            continue;
        }

        void *destination = (uint8_t *) settings + field->offset;
        switch (field->type) {
            case SETTING_COLOR:
                *(GColor *) destination = GColorFromHEX(tuple_to_int(tuple));
                break;
            case SETTING_UINT8:
                *(uint8_t *) destination = tuple_to_uint8(tuple);
                break;
            case SETTING_UINT16: {
                const int value = tuple_to_int(tuple);
                const uint16_t limited_value = value < 0 ? 0 : (value > UINT16_MAX ? UINT16_MAX : value);
                // ClaySettings is packed, so the field may be unaligned
                memcpy(destination, &limited_value, sizeof(limited_value));
                break;
            }
            case SETTING_PERCENT: {
                // ClaySettings is packed, so the field may be unaligned
                const float value = (float) tuple_to_int(tuple) / 100.0f;
                memcpy(destination, &value, sizeof(value));
                break;
            }
        }
        return true;
    }
    return false;
}

static bool apply_bool_setting(ClaySettings *settings, const Tuple *tuple) {
    const uint32_t key = tuple->key;
    const bool value = tuple_to_int(tuple) == 1;

    if (key == MESSAGE_KEY_ToggleDotAutoScale) {
        settings->DotAutoScale = value;
    } else if (key == MESSAGE_KEY_ShowYear) {
        settings->ShowYear = value;
    } else if (key == MESSAGE_KEY_ShowWeekdayAbbreviation) {
        settings->ShowWeekdayAbbreviation = value;
    } else if (key == MESSAGE_KEY_WeekdayAbbreviationUppercase) {
        settings->WeekdayAbbreviationUppercase = value;
    } else if (key == MESSAGE_KEY_DateZeroPadding) {
        settings->DateZeroPadding = value;
    } else if (key == MESSAGE_KEY_WeatherUseSimulation) {
        settings->WeatherUseSimulation = value;
    } else if (key == MESSAGE_KEY_WeatherUseApparentTemp) {
        settings->WeatherUseApparentTemp = value;
    } else if (key == MESSAGE_KEY_ShowAmPm) {
        settings->ShowAmPm = value;
    } else {
        return false;
    }
    return true;
}

static bool apply_setting(ClaySettings *settings, const Tuple *tuple) {
    if (tuple->key == MESSAGE_KEY_Theme) {
        apply_cstring_setting_from_tuple(tuple, settings->ThemeValue, sizeof(settings->ThemeValue));
        return true;
    }
    return apply_field_setting(settings, tuple) || apply_bool_setting(settings, tuple);
}

static void handle_settings_message(DictionaryIterator *iterator) {
    ClaySettings *settings = clay_get_settings();
    bool has_settings_update = false;

    for (const Tuple *t = dict_read_first(iterator); t != NULL; t = dict_read_next(iterator)) {
        has_settings_update |= apply_setting(settings, t);
    }

    if (has_settings_update) {
        s_unanswered_requests &= ~PHONE_REQUEST_SETTINGS;
        clay_sanitize_settings(settings);
        settings->InitialSyncDone = true;
        clay_log_settings_debug("received settings update", settings);
        // The phone sends the stored settings again when the preview ends
        if (dict_find(iterator, MESSAGE_KEY_SettingsPreview) == NULL) {
            clay_save_settings(settings);
        }
        window_reload_layout(settings, main_get_window());
    }
}

static void inbox_received_callback(DictionaryIterator *iterator, void *context) {
    const Tuple *first = dict_read_first(iterator);
    if (first == NULL) {
        return;
    }

    if (first->key == MESSAGE_KEY_PhoneReady) {
        handle_phone_ready();
    } else if (first->key == MESSAGE_KEY_PreviewLight) {
        backlight_keep_on(tuple_to_int(first) == 1);
    } else if (first->key == MESSAGE_KEY_ComplicationTexts) {
        if (first->type == TUPLE_CSTRING) {
            complication_set_texts(first->value->cstring);
        }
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

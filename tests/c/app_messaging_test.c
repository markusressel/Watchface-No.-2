#include "unity/unity.h"
#include <time.h>
#include <pebble.h>
#include <stdlib.h>
#include <string.h>

// Mock MESSAGE_KEYs
uint32_t MESSAGE_KEY_AppReady = 1;
uint32_t MESSAGE_KEY_PhoneReady = 110;
uint32_t MESSAGE_KEY_RequestSettings = 2;
uint32_t MESSAGE_KEY_RequestWeatherData = 109;
uint32_t MESSAGE_KEY_Theme = 3;
uint32_t MESSAGE_KEY_BackgroundColor = 4;
uint32_t MESSAGE_KEY_TimeTextColor = 5;
uint32_t MESSAGE_KEY_DateTextColor = 6;
uint32_t MESSAGE_KEY_WeekdayTextColor = 65;
uint32_t MESSAGE_KEY_DateSeparatorColor = 66;
uint32_t MESSAGE_KEY_BatteryFrameColor = 7;
uint32_t MESSAGE_KEY_BatteryFillColor = 8;
uint32_t MESSAGE_KEY_BatteryLowColor = 9;
uint32_t MESSAGE_KEY_BatteryWidth = 87;
uint32_t MESSAGE_KEY_WeatherTextColor = 10;
uint32_t MESSAGE_KEY_WeatherMaxTempColor = 11;
uint32_t MESSAGE_KEY_WeatherCurrentTempColor = 12;
uint32_t MESSAGE_KEY_WeatherMinTempColor = 13;
uint32_t MESSAGE_KEY_WeatherAxisTickColor = 14;
uint32_t MESSAGE_KEY_WeatherIndicatorColor = 15;
uint32_t MESSAGE_KEY_WeatherSeparatorColor = 67;
uint32_t MESSAGE_KEY_ForecastTempColorM10 = 16;
uint32_t MESSAGE_KEY_ForecastTempColor0 = 17;
uint32_t MESSAGE_KEY_ForecastTempColor10 = 18;
uint32_t MESSAGE_KEY_ForecastTempColor20 = 19;
uint32_t MESSAGE_KEY_ForecastTempColor30 = 20;
uint32_t MESSAGE_KEY_ForecastTempColor40 = 21;
uint32_t MESSAGE_KEY_ForecastRainColor0 = 22;
uint32_t MESSAGE_KEY_ForecastRainColor3 = 23;
uint32_t MESSAGE_KEY_ForecastRainColor10 = 24;
uint32_t MESSAGE_KEY_ForecastRainColor50 = 25;
uint32_t MESSAGE_KEY_ForecastRainColor100 = 26;
uint32_t MESSAGE_KEY_StepcountTextColor = 27;
uint32_t MESSAGE_KEY_HeartrateTextColor = 28;
uint32_t MESSAGE_KEY_ComplicationTextColor = 68;
uint32_t MESSAGE_KEY_ComplicationTexts = 109;
uint32_t MESSAGE_KEY_WeatherSlot1 = 29;
uint32_t MESSAGE_KEY_WeatherSlot2 = 30;
uint32_t MESSAGE_KEY_WeatherSlot3 = 31;
uint32_t MESSAGE_KEY_LowBatteryThreshold = 32;
uint32_t MESSAGE_KEY_SliderDigitWidth = 33;
uint32_t MESSAGE_KEY_SliderDotWidth = 34;
uint32_t MESSAGE_KEY_SliderDotHeight = 35;
uint32_t MESSAGE_KEY_SliderDotHorizontalGap = 36;
uint32_t MESSAGE_KEY_SliderDotVerticalGap = 37;
uint32_t MESSAGE_KEY_ToggleDotAutoScale = 38;
uint32_t MESSAGE_KEY_SliderDotScaleFactorPercent = 39;
uint32_t MESSAGE_KEY_ShowYear = 40;
uint32_t MESSAGE_KEY_DateZeroPadding = 64;
uint32_t MESSAGE_KEY_ShowSeconds = 41;
uint32_t MESSAGE_KEY_ShowWeekdayAbbreviation = 42;
uint32_t MESSAGE_KEY_WeekdayAbbreviationUppercase = 43;
uint32_t MESSAGE_KEY_WeatherUseSimulation = 44;
uint32_t MESSAGE_KEY_WeatherUseApparentTemp = 56;
uint32_t MESSAGE_KEY_SliderWeatherForecastPreviewHoursCount = 45;
uint32_t MESSAGE_KEY_WeatherUpdateIntervalMinutes = 46;
uint32_t MESSAGE_KEY_Row0Widget = 47;
uint32_t MESSAGE_KEY_Row1Widget = 48;
uint32_t MESSAGE_KEY_Row2Widget = 49;
uint32_t MESSAGE_KEY_Row3Widget = 50;
uint32_t MESSAGE_KEY_Row4Widget = 51;
uint32_t MESSAGE_KEY_Row5Widget = 52;
uint32_t MESSAGE_KEY_Row6Widget = 53;
uint32_t MESSAGE_KEY_LayoutRowCount = 54;
uint32_t MESSAGE_KEY_SliderTimeRowRatioPercent = 55;

uint32_t MESSAGE_KEY_WEATHER_TEMPERATURE_CURRENT = 100;
uint32_t MESSAGE_KEY_WEATHER_TEMPERATURE_MIN = 101;
uint32_t MESSAGE_KEY_WEATHER_TEMPERATURE_MAX = 102;
uint32_t MESSAGE_KEY_WEATHER_CONDITION = 103;
uint32_t MESSAGE_KEY_WEATHER_RAIN_NEXT_HOUR_MM_X10 = 104;
uint32_t MESSAGE_KEY_WEATHER_RAIN_POP_PERCENT = 105;
uint32_t MESSAGE_KEY_WEATHER_TEMP_FORECAST_ENCODED = 106;
uint32_t MESSAGE_KEY_WEATHER_RAIN_FORECAST_MM_X10_ENCODED = 107;
uint32_t MESSAGE_KEY_WEATHER_FORECAST_START_TS = 108;
uint32_t MESSAGE_KEY_DotRing = 901;
uint32_t MESSAGE_KEY_DotRing2 = 921;
uint32_t MESSAGE_KEY_DotRing3 = 922;
uint32_t MESSAGE_KEY_StepGoal = 902;
uint32_t MESSAGE_KEY_ShowAmPm = 903;
uint32_t MESSAGE_KEY_DateFormat = 904;
uint32_t MESSAGE_KEY_TimeFont = 906;
uint32_t MESSAGE_KEY_ThemeContrast = 907;
uint32_t MESSAGE_KEY_ThemeIntensity = 908;
uint32_t MESSAGE_KEY_SettingsPreview = 909;
uint32_t MESSAGE_KEY_PreviewLight = 910;
uint32_t MESSAGE_KEY_Is24hClock = 911;
uint32_t MESSAGE_KEY_TemperatureUnit = 905;

#include "../../src/c/app_messaging/app_messaging.h"

// Mock dependencies
#include "../../src/c/settings/clay_settings.h"
#include "../../src/c/weather/weather_data.h"
#include "../../src/c/ui/window.h"

// Mock weather data
static WeatherData s_test_weather_data;
WeatherData *weather_get_data() { return &s_test_weather_data; }

// Use the real settings, received values have to be sanitized like persisted ones
#include "../../src/c/settings/clay_settings.c"
#define s_test_settings (*clay_get_settings())

// Mock main functions
static int s_layout_reload_count = 0;
void window_reload_layout(ClaySettings *settings, Window *window) {
    s_layout_reload_count++;
}

Window *main_get_window() { return (Window *) 1; }

// Mock weather functions
void weather_init_data() {
}

static int s_update_weather_count = 0;
void update_weather() {
    s_update_weather_count++;
}

static int s_update_weather_forecast_count = 0;
void update_weather_forecast() {
    s_update_weather_forecast_count++;
}

static int s_backlight = -1;
void backlight_keep_on(const bool on) { s_backlight = on; }

static char s_complication_texts[64];
void complication_set_texts(const char *texts) {
    strncpy(s_complication_texts, texts, sizeof(s_complication_texts) - 1);
}

void reset_mock_dict() {
    s_mock_tuple_count = 0;
    memset(s_mock_tuples, 0, sizeof(s_mock_tuples));
}

void add_mock_int_tuple(uint32_t key, int32_t value) {
    if (s_mock_tuple_count < MAX_TUPLES) {
        s_mock_tuples[s_mock_tuple_count].key = key;
        s_mock_tuples[s_mock_tuple_count].type = TUPLE_INT;
        s_mock_tuples[s_mock_tuple_count].value[0].int32 = value;
        s_mock_tuple_count++;
    }
}

void add_mock_string_tuple(uint32_t key, const char *value) {
    if (s_mock_tuple_count < MAX_TUPLES) {
        s_mock_tuples[s_mock_tuple_count].key = key;
        s_mock_tuples[s_mock_tuple_count].type = TUPLE_CSTRING;
        strncpy(s_mock_tuples[s_mock_tuple_count].value[0].cstring, value, sizeof(s_mock_tuples[s_mock_tuple_count].value[0].cstring));
        s_mock_tuples[s_mock_tuple_count].length = strlen(value) + 1;
        s_mock_tuple_count++;
    }
}

// Custom dict_find for the test
Tuple *my_dict_find(const DictionaryIterator *iter, uint32_t key) {
    for (int i = 0; i < s_mock_tuple_count; i++) {
        if (s_mock_tuples[i].key == key) {
            return &s_mock_tuples[i];
        }
    }
    return NULL;
}

#include "../../src/c/app_messaging/forecast_series.c"
#include "../../src/c/app_messaging/app_messaging.c"

// Start every test with an idle outbox and without queued requests, like after an app launch
static void reset_messaging(void) {
    s_mock_app_message_outbox_begin_result = APP_MSG_OK;
    s_mock_app_message_outbox_send_result = APP_MSG_OK;
    app_messaging_initialize();
    s_mock_outbox_tracks_in_flight = true;
    s_mock_connected = true;
    app_messaging_connection_changed(true);
    for (int i = 0; i < 10 && (s_mock_outbox_in_flight || s_mock_active_timer_count > 0); i++) {
        if (s_mock_outbox_in_flight) {
            mock_outbox_complete(APP_MSG_OK);
        } else {
            mock_timer_fire();
        }
    }
    s_unanswered_requests = 0;
    s_mock_outbox_key_count = 0;
    s_app_message_outbox_send_count = 0;
}

void setUp(void) {
    mock_storage_reset();
    memset(&s_test_settings, 0, sizeof(ClaySettings));
    memset(&s_test_weather_data, 0, sizeof(WeatherData));
    reset_mock_dict();
    s_app_message_outbox_send_count = 0;
    s_dict_find_func = my_dict_find;
    reset_messaging();
}

void tearDown(void) {
}

void test_app_messaging_send_app_ready(void) {
    app_messaging_send_app_ready();
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);
}

void test_inbox_received_settings_update(void) {
    add_mock_string_tuple(MESSAGE_KEY_Theme, "DARK");
    add_mock_string_tuple(MESSAGE_KEY_BackgroundColor, "0xFFFFFF");
    add_mock_string_tuple(MESSAGE_KEY_WeekdayTextColor, "0x0000AA");
    add_mock_string_tuple(MESSAGE_KEY_DateSeparatorColor, "0x000055");
    add_mock_string_tuple(MESSAGE_KEY_WeatherSeparatorColor, "0x0000FF");
    add_mock_int_tuple(MESSAGE_KEY_DateZeroPadding, 1);
    add_mock_int_tuple(MESSAGE_KEY_BatteryWidth, 1);

    inbox_received_callback(NULL, NULL);

    TEST_ASSERT_EQUAL_STRING("DARK", s_test_settings.ThemeValue);
    TEST_ASSERT_EQUAL_HEX(0xFF, s_test_settings.BackgroundColor.argb);
    TEST_ASSERT_EQUAL_HEX(0xAA, s_test_settings.WeekdayTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(0x55, s_test_settings.DateSeparatorColor.argb);
    TEST_ASSERT_EQUAL_HEX(0xFF, s_test_settings.WeatherSeparatorColor.argb);
    TEST_ASSERT_TRUE(s_test_settings.DateZeroPadding);
    TEST_ASSERT_EQUAL_INT(1, s_test_settings.BatteryWidth);
    TEST_ASSERT_TRUE(s_test_settings.InitialSyncDone);
}

void test_inbox_received_row_count_uses_platform_limits(void) {
#if defined(PBL_PLATFORM_EMERY)
    const int max_rows = 7;
#else
    const int max_rows = 5;
#endif
    add_mock_int_tuple(MESSAGE_KEY_LayoutRowCount, 7);
    inbox_received_callback(NULL, NULL);
    TEST_ASSERT_EQUAL_INT(max_rows, s_test_settings.LayoutRowCount);

    // The same value has to be shown after a restart
    TEST_ASSERT_EQUAL_INT(max_rows, clay_load_settings()->LayoutRowCount);

    reset_mock_dict();
    add_mock_int_tuple(MESSAGE_KEY_LayoutRowCount, 1);
    inbox_received_callback(NULL, NULL);
    TEST_ASSERT_EQUAL_INT(5, s_test_settings.LayoutRowCount);
}

void test_inbox_received_settings_are_sanitized(void) {
    add_mock_int_tuple(MESSAGE_KEY_SliderDotWidth, 9);
    add_mock_int_tuple(MESSAGE_KEY_SliderDotScaleFactorPercent, 0);
    add_mock_int_tuple(MESSAGE_KEY_SliderTimeRowRatioPercent, 1000);
    add_mock_int_tuple(MESSAGE_KEY_Row0Widget, WIDGET_COUNT);

    inbox_received_callback(NULL, NULL);

    TEST_ASSERT_EQUAL_INT(3, s_test_settings.DotWidth);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, s_test_settings.DotScaleFactor);
    TEST_ASSERT_EQUAL_FLOAT(DEFAULT_TIME_ROW_RATIO, s_test_settings.TimeRowRatio);
    TEST_ASSERT_EQUAL_INT(WIDGET_WEATHER_FORECAST, s_test_settings.RowWidgets[0]);
}

void test_inbox_received_settings_do_not_wrap(void) {
    // All of these are valid values after wrapping to uint8_t
    add_mock_int_tuple(MESSAGE_KEY_LowBatteryThreshold, 256 + 10);
    add_mock_int_tuple(MESSAGE_KEY_BatteryWidth, 256 + 44);
    add_mock_int_tuple(MESSAGE_KEY_SliderDigitWidth, 256 + 3);
    add_mock_int_tuple(MESSAGE_KEY_Row1Widget, 256 + WIDGET_TIME);
    add_mock_int_tuple(MESSAGE_KEY_WeatherSlot1, 256);
    add_mock_int_tuple(MESSAGE_KEY_SliderWeatherForecastPreviewHoursCount, 20 - 256);

    inbox_received_callback(NULL, NULL);

    TEST_ASSERT_EQUAL_INT(30, s_test_settings.LowBatteryThreshold);
    TEST_ASSERT_EQUAL_INT(100, s_test_settings.BatteryWidth);
    TEST_ASSERT_EQUAL_INT(4, s_test_settings.DigitWidth);
    TEST_ASSERT_EQUAL_INT(WIDGET_WEATHER, s_test_settings.RowWidgets[1]);
    TEST_ASSERT_EQUAL_INT(2, s_test_settings.WeatherSlot1);
    TEST_ASSERT_EQUAL_INT(6, s_test_settings.SliderWeatherForecastPreviewHoursCount);
}

// The config page is the authority for the settings
#define CONFIG_PAGE_PATH "src/js-config/configPage.js"

#define CONFIG_KEY(name) {#name, &MESSAGE_KEY_##name}
static const struct {
    const char *name;
    const uint32_t *key;
} s_settings_keys[] = {
    CONFIG_KEY(LayoutRowCount),
    CONFIG_KEY(Row0Widget),
    CONFIG_KEY(Row1Widget),
    CONFIG_KEY(Row2Widget),
    CONFIG_KEY(Row3Widget),
    CONFIG_KEY(Row4Widget),
    CONFIG_KEY(Row5Widget),
    CONFIG_KEY(Row6Widget),
    CONFIG_KEY(ShowSeconds),
    CONFIG_KEY(ShowYear),
    CONFIG_KEY(ShowWeekdayAbbreviation),
    CONFIG_KEY(WeekdayAbbreviationUppercase),
    CONFIG_KEY(DateZeroPadding),
    CONFIG_KEY(WeatherUseApparentTemp),
    CONFIG_KEY(WeatherSlot1),
    CONFIG_KEY(WeatherSlot2),
    CONFIG_KEY(WeatherSlot3),
    CONFIG_KEY(SliderWeatherForecastPreviewHoursCount),
    CONFIG_KEY(WeatherUpdateIntervalMinutes),
    CONFIG_KEY(LowBatteryThreshold),
    CONFIG_KEY(BatteryWidth),
    CONFIG_KEY(SliderDigitWidth),
    CONFIG_KEY(SliderDotWidth),
    CONFIG_KEY(SliderDotHeight),
    CONFIG_KEY(SliderDotHorizontalGap),
    CONFIG_KEY(SliderDotVerticalGap),
    CONFIG_KEY(ToggleDotAutoScale),
    CONFIG_KEY(SliderTimeRowRatioPercent),
    CONFIG_KEY(SliderDotScaleFactorPercent),
    CONFIG_KEY(Theme),
    CONFIG_KEY(BackgroundColor),
    CONFIG_KEY(TimeTextColor),
    CONFIG_KEY(DateTextColor),
    CONFIG_KEY(WeekdayTextColor),
    CONFIG_KEY(DateSeparatorColor),
    CONFIG_KEY(BatteryFrameColor),
    CONFIG_KEY(BatteryFillColor),
    CONFIG_KEY(BatteryLowColor),
    CONFIG_KEY(WeatherMaxTempColor),
    CONFIG_KEY(WeatherCurrentTempColor),
    CONFIG_KEY(WeatherMinTempColor),
    CONFIG_KEY(WeatherSeparatorColor),
    CONFIG_KEY(WeatherTextColor),
    CONFIG_KEY(WeatherAxisTickColor),
    CONFIG_KEY(WeatherIndicatorColor),
#if defined(PBL_COLOR)
    CONFIG_KEY(ForecastTempColorM10),
    CONFIG_KEY(ForecastTempColor0),
    CONFIG_KEY(ForecastTempColor10),
    CONFIG_KEY(ForecastTempColor20),
    CONFIG_KEY(ForecastTempColor30),
    CONFIG_KEY(ForecastTempColor40),
    CONFIG_KEY(ForecastRainColor0),
    CONFIG_KEY(ForecastRainColor3),
    CONFIG_KEY(ForecastRainColor10),
    CONFIG_KEY(ForecastRainColor50),
    CONFIG_KEY(ForecastRainColor100),
#endif
    CONFIG_KEY(StepcountTextColor),
    CONFIG_KEY(HeartrateTextColor),
    CONFIG_KEY(ComplicationTextColor),
    CONFIG_KEY(WeatherUseSimulation),
    CONFIG_KEY(DotRing),
    CONFIG_KEY(DotRing2),
    CONFIG_KEY(DotRing3),
    CONFIG_KEY(StepGoal),
    CONFIG_KEY(ShowAmPm),
    CONFIG_KEY(DateFormat),
    CONFIG_KEY(TemperatureUnit),
    CONFIG_KEY(TimeFont),
    CONFIG_KEY(ThemeContrast),
    CONFIG_KEY(ThemeIntensity),
};
#define SETTINGS_KEY_COUNT ((int) (sizeof(s_settings_keys) / sizeof(s_settings_keys[0])))

// Settings that never reach the watch
static const char *s_phone_only_keys[] = {"ClearWeatherCache"};

// Black and white watches ignore them
static bool is_unsupported_forecast_color(const char *name) {
#if defined(PBL_COLOR)
    return false;
#else
    return strncmp(name, "ForecastTempColor", 17) == 0 || strncmp(name, "ForecastRainColor", 17) == 0;
#endif
}

static bool is_known_settings_key(const char *name) {
    // The phone reads the plugins, so Row<N>Complication and Row<N>ComplicationEntry never reach the watch
    if (strstr(name, "Complication") != NULL && strncmp(name, "Row", 3) == 0) return true;
    for (size_t i = 0; i < sizeof(s_phone_only_keys) / sizeof(s_phone_only_keys[0]); i++) {
        if (strcmp(name, s_phone_only_keys[i]) == 0) return true;
    }
    for (int i = 0; i < SETTINGS_KEY_COUNT; i++) {
        if (strcmp(name, s_settings_keys[i].name) == 0) return true;
    }
    return false;
}

void test_complication_texts_are_forwarded(void) {
    s_complication_texts[0] = '\0';
    s_layout_reload_count = 0;
    reset_mock_dict();
    add_mock_string_tuple(MESSAGE_KEY_ComplicationTexts, "18*C\n87%");
    inbox_received_callback(NULL, NULL);
    TEST_ASSERT_EQUAL_STRING("18*C\n87%", s_complication_texts);
    TEST_ASSERT_EQUAL_INT(0, s_layout_reload_count);
}

void test_complication_texts_of_wrong_type_are_ignored(void) {
    s_complication_texts[0] = '\0';
    reset_mock_dict();
    add_mock_int_tuple(MESSAGE_KEY_ComplicationTexts, 5);
    inbox_received_callback(NULL, NULL);
    TEST_ASSERT_EQUAL_STRING("", s_complication_texts);
}

void test_all_config_page_keys_are_known(void) {
    FILE *file = fopen(CONFIG_PAGE_PATH, "r");
    TEST_ASSERT_NOT_NULL_MESSAGE(file, "The tests have to run in the repository root");

    int key_count = 0;
    char line[1024];
    while (fgets(line, sizeof(line), file)) {
        char name[64];
        const char *item = strstr(line, "\"messageKey\":");
        if (item && sscanf(item, "\"messageKey\": \"%63[^\"]\"", name) == 1) {
            key_count++;
            // Handle new keys in app_messaging.c and add them to s_settings_keys, or to s_phone_only_keys
            TEST_ASSERT_TRUE_MESSAGE(is_known_settings_key(name) || is_unsupported_forecast_color(name), name);
        }
    }
    fclose(file);
    TEST_ASSERT_GREATER_THAN_INT(SETTINGS_KEY_COUNT - 1, key_count);
}

// Receives a single value on top of the default settings
static ClaySettings settings_after_receiving(uint32_t key, int value) {
    reset_mock_dict();
    clay_reset_to_default_settings(&s_test_settings);
    if (key == MESSAGE_KEY_Theme) {
        add_mock_string_tuple(key, value == 0 ? THEME_DARK_STR : THEME_CUSTOM_STR);
    } else {
        add_mock_int_tuple(key, value);
    }
    inbox_received_callback(NULL, NULL);
    return s_test_settings;
}

void test_every_settings_key_changes_its_own_field(void) {
    static const int values[] = {0, 1, 2, 5, 20, 150, 2000};
    uint8_t used_bits[sizeof(ClaySettings)] = {0};

    for (int i = 0; i < SETTINGS_KEY_COUNT; i++) {
        const char *name = s_settings_keys[i].name;
        uint8_t changed_bits[sizeof(ClaySettings)] = {0};
        bool changed = false;

        for (size_t v = 0; v < sizeof(values) / sizeof(values[0]); v++) {
            const ClaySettings received = settings_after_receiving(*s_settings_keys[i].key, values[v]);
            TEST_ASSERT_TRUE_MESSAGE(received.InitialSyncDone, name);

            ClaySettings expected = *clay_reset_to_default_settings(&s_test_settings);
            expected.InitialSyncDone = true;
            for (size_t b = 0; b < sizeof(ClaySettings); b++) {
                changed_bits[b] |= ((const uint8_t *) &received)[b] ^ ((const uint8_t *) &expected)[b];
                changed |= changed_bits[b] != 0;
            }
        }

        // The row count can't change here, only emery supports more than the minimum
        TEST_ASSERT_TRUE_MESSAGE(changed || strcmp(name, "LayoutRowCount") == 0, name);
        for (size_t b = 0; b < sizeof(ClaySettings); b++) {
            TEST_ASSERT_EQUAL_HEX8_MESSAGE(0, used_bits[b] & changed_bits[b], name);
            used_bits[b] |= changed_bits[b];
        }
    }
}

void test_unknown_keys_are_no_settings_update(void) {
    s_test_settings.InitialSyncDone = false;
    add_mock_int_tuple(999, 1);
    inbox_received_callback(NULL, NULL);
    TEST_ASSERT_FALSE(s_test_settings.InitialSyncDone);
}

void test_inbox_received_weather_data(void) {
    add_mock_int_tuple(MESSAGE_KEY_WEATHER_TEMPERATURE_CURRENT, 22);
    add_mock_int_tuple(MESSAGE_KEY_WEATHER_TEMPERATURE_MIN, 15);
    add_mock_int_tuple(MESSAGE_KEY_WEATHER_TEMPERATURE_MAX, 28);
    add_mock_string_tuple(MESSAGE_KEY_WEATHER_CONDITION, "Clear");
    add_mock_string_tuple(MESSAGE_KEY_WEATHER_TEMP_FORECAST_ENCODED, "20,21,22");

    inbox_received_callback(NULL, NULL);

    TEST_ASSERT_EQUAL_INT(22, s_test_weather_data.CurrentTemperature);
    TEST_ASSERT_EQUAL_INT(15, s_test_weather_data.MinTemperature);
    TEST_ASSERT_EQUAL_INT(28, s_test_weather_data.MaxTemperature);
    TEST_ASSERT_EQUAL_STRING("Clear", s_test_weather_data.CurrentConditions);

    TEST_ASSERT_EQUAL_INT(3, s_test_weather_data.TemperatureForecastCount);
    TEST_ASSERT_NOT_NULL(s_test_weather_data.TemperatureForecast);
    TEST_ASSERT_EQUAL_INT(20, s_test_weather_data.TemperatureForecast[0]);
    TEST_ASSERT_EQUAL_INT(21, s_test_weather_data.TemperatureForecast[1]);
    TEST_ASSERT_EQUAL_INT(22, s_test_weather_data.TemperatureForecast[2]);
}

static void receive_weather(const char *temp_forecast, const char *rain_forecast, int start_timestamp) {
    reset_mock_dict();
    add_mock_int_tuple(MESSAGE_KEY_WEATHER_TEMPERATURE_CURRENT, 22);
    add_mock_int_tuple(MESSAGE_KEY_WEATHER_TEMPERATURE_MIN, 15);
    add_mock_int_tuple(MESSAGE_KEY_WEATHER_TEMPERATURE_MAX, 28);
    add_mock_string_tuple(MESSAGE_KEY_WEATHER_CONDITION, "");
    add_mock_string_tuple(MESSAGE_KEY_WEATHER_TEMP_FORECAST_ENCODED, temp_forecast);
    add_mock_string_tuple(MESSAGE_KEY_WEATHER_RAIN_FORECAST_MM_X10_ENCODED, rain_forecast);
    add_mock_int_tuple(MESSAGE_KEY_WEATHER_FORECAST_START_TS, start_timestamp);
    inbox_received_callback(NULL, NULL);
}

void test_received_weather_is_drawn_and_marked_for_saving(void) {
    s_update_weather_count = 0;
    s_update_weather_forecast_count = 0;
    receive_weather("20,21,22", "1,2,3", 1000);
    TEST_ASSERT_TRUE(s_test_weather_data.is_dirty);
    TEST_ASSERT_EQUAL_INT(1, s_update_weather_count);
    TEST_ASSERT_EQUAL_INT(1, s_update_weather_forecast_count);
}

void test_received_settings_are_saved_and_shown(void) {
    clay_save_settings(clay_reset_to_default_settings(clay_get_settings()));
    s_layout_reload_count = 0;
    add_mock_int_tuple(MESSAGE_KEY_ShowSeconds, 1);
    inbox_received_callback(NULL, NULL);
    TEST_ASSERT_EQUAL_INT(1, s_layout_reload_count);

    clay_reset_to_default_settings(clay_get_settings());
    TEST_ASSERT_FALSE(s_test_settings.ShowSeconds);
    TEST_ASSERT_TRUE(clay_load_settings()->ShowSeconds);
}

void test_preview_is_shown_but_not_saved(void) {
    clay_save_settings(clay_reset_to_default_settings(clay_get_settings()));
    s_layout_reload_count = 0;
    add_mock_int_tuple(MESSAGE_KEY_ShowSeconds, 1);
    add_mock_int_tuple(MESSAGE_KEY_SettingsPreview, 1);
    inbox_received_callback(NULL, NULL);
    TEST_ASSERT_EQUAL_INT(1, s_layout_reload_count);
    TEST_ASSERT_TRUE(s_test_settings.ShowSeconds);

    TEST_ASSERT_FALSE(clay_load_settings()->ShowSeconds);
}

void test_light_is_no_settings_update(void) {
    s_layout_reload_count = 0;
    add_mock_int_tuple(MESSAGE_KEY_PreviewLight, 1);
    inbox_received_callback(NULL, NULL);
    TEST_ASSERT_EQUAL_INT(1, s_backlight);
    s_mock_tuples[0].value[0].int32 = 0;
    inbox_received_callback(NULL, NULL);
    TEST_ASSERT_EQUAL_INT(0, s_backlight);
    TEST_ASSERT_EQUAL_INT(0, s_layout_reload_count);
}

void test_inbox_fits_the_largest_message(void) {
    // All settings, or a forecast of 24 hours, need up to about 860 bytes
    app_messaging_initialize();
    TEST_ASSERT_GREATER_OR_EQUAL_UINT32(1024, s_mock_inbox_size);
}

void test_weather_data_does_not_use_the_heap(void) {
    mock_memory_reset();
    receive_weather("20,21,22", "1,2,3", 1000);
    // weather_data.c clears expired data with memset(), so nothing in there may own heap memory
    TEST_ASSERT_EQUAL_INT(0, mock_memory_alloc_count());
}

void test_clear_message_removes_the_forecast(void) {
    receive_weather("20,21,22", "1,2,3", 1000);
    TEST_ASSERT_EQUAL_INT(3, s_test_weather_data.RainForecastMmX10Count);
    TEST_ASSERT_EQUAL_INT(3, s_test_weather_data.RainForecastMmX10[2]);

    receive_weather("", "", 0);
    TEST_ASSERT_EQUAL_INT(0, s_test_weather_data.TemperatureForecastCount);
    TEST_ASSERT_EQUAL_INT(0, s_test_weather_data.RainForecastMmX10Count);
    TEST_ASSERT_EQUAL_INT(0, s_test_weather_data.ForecastStartTimestamp);
}

void test_inbox_received_weather_does_not_clear_sync_pending(void) {
    // Start with sync pending
    s_test_settings.InitialSyncDone = false;

    // Simulate only weather keys are in the message
    add_mock_int_tuple(MESSAGE_KEY_WEATHER_TEMPERATURE_CURRENT, 22);

    inbox_received_callback(NULL, NULL);

    // Sync should still be pending because we didn't receive any settings keys
    TEST_ASSERT_FALSE(s_test_settings.InitialSyncDone);
}

void test_settings_request_is_sent_after_the_message_in_flight(void) {
    app_messaging_send_app_ready(); // occupies the outbox

    app_messaging_send_app_ready_and_request_settings();
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);

    mock_outbox_complete(APP_MSG_OK);
    TEST_ASSERT_EQUAL_INT(2, s_app_message_outbox_send_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestSettings));

    mock_outbox_complete(APP_MSG_OK);
    TEST_ASSERT_EQUAL_INT(2, s_app_message_outbox_send_count);
    TEST_ASSERT_EQUAL_INT(0, s_mock_active_timer_count);
}

void test_failed_settings_request_is_retried_after_a_delay(void) {
    app_messaging_send_app_ready_and_request_settings();
    mock_outbox_complete(APP_MSG_SEND_TIMEOUT);

    // Not immediately, but with a delay
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);
    TEST_ASSERT_EQUAL_INT(1, s_mock_active_timer_count);
    TEST_ASSERT_GREATER_OR_EQUAL_UINT32(1000, s_mock_timer_timeout_ms);

    mock_timer_fire();
    TEST_ASSERT_EQUAL_INT(2, s_app_message_outbox_send_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_AppReady));
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_Is24hClock));
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestSettings));

    mock_outbox_complete(APP_MSG_OK);
    TEST_ASSERT_EQUAL_INT(2, s_app_message_outbox_send_count);
    TEST_ASSERT_EQUAL_INT(0, s_mock_active_timer_count);
}

void test_nothing_is_sent_after_a_failed_begin(void) {
    s_mock_app_message_outbox_begin_result = APP_MSG_BUSY;
    app_messaging_send_app_ready();
    app_messaging_send_app_ready_and_request_settings();
    TEST_ASSERT_EQUAL_INT(0, s_app_message_outbox_send_count);
    TEST_ASSERT_EQUAL_INT(1, s_mock_active_timer_count);

    s_mock_app_message_outbox_begin_result = APP_MSG_OK;
    mock_timer_fire();
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestSettings));
}

void test_weather_and_settings_requests_are_combined(void) {
    app_messaging_send_app_ready(); // occupies the outbox
    app_messaging_request_weather();
    app_messaging_send_app_ready_and_request_settings();

    mock_outbox_complete(APP_MSG_OK);
    TEST_ASSERT_EQUAL_INT(2, s_app_message_outbox_send_count);
    TEST_ASSERT_EQUAL_INT(2, s_mock_outbox_key_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestWeatherData));
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestSettings));
}

static void receive_phone_ready(void) {
    reset_mock_dict();
    add_mock_int_tuple(MESSAGE_KEY_PhoneReady, 1);
    inbox_received_callback(NULL, NULL);
}

// Let all attempts fail. Returns the number of messages sent, up to max_attempts.
static int fail_all_attempts(int max_attempts) {
    int attempts = 0;
    while (s_mock_outbox_in_flight && attempts < max_attempts) {
        attempts++;
        mock_outbox_complete(APP_MSG_SEND_TIMEOUT);
        TEST_ASSERT_LESS_OR_EQUAL_INT(1, s_mock_active_timer_count);
        if (s_mock_active_timer_count > 0) {
            mock_timer_fire();
        }
    }
    return attempts;
}

void test_weather_request_gives_up_if_the_phone_does_not_answer(void) {
    app_messaging_request_weather();
    TEST_ASSERT_LESS_THAN_INT(15, fail_all_attempts(100));
    TEST_ASSERT_EQUAL_INT(0, s_mock_active_timer_count);

    // A later request starts over
    s_app_message_outbox_send_count = 0;
    app_messaging_request_weather();
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);
    mock_outbox_complete(APP_MSG_SEND_TIMEOUT);
    TEST_ASSERT_EQUAL_INT(1, s_mock_active_timer_count);
}

void test_settings_request_gives_up_until_the_phone_is_ready(void) {
    app_messaging_send_app_ready_and_request_settings();
    TEST_ASSERT_LESS_THAN_INT(15, fail_all_attempts(100));
    TEST_ASSERT_EQUAL_INT(0, s_mock_active_timer_count);

    s_app_message_outbox_send_count = 0;
    receive_phone_ready();
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestSettings));

    // The next failure is retried quickly again
    mock_outbox_complete(APP_MSG_SEND_TIMEOUT);
    TEST_ASSERT_EQUAL_UINT32(1000, s_mock_timer_timeout_ms);
}

void test_settings_request_is_repeated_on_reconnect_after_giving_up(void) {
    app_messaging_send_app_ready_and_request_settings();
    fail_all_attempts(100);

    s_app_message_outbox_send_count = 0;
    app_messaging_connection_changed(false);
    app_messaging_connection_changed(true);
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestSettings));
}

void test_weather_is_not_requested_twice_while_waiting_for_the_answer(void) {
    app_messaging_request_weather();
    mock_outbox_complete(APP_MSG_OK);
    app_messaging_request_weather();
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);

    // No answer for a while
    s_weather_request_time -= WEATHER_ANSWER_TIMEOUT_S;
    app_messaging_request_weather();
    TEST_ASSERT_EQUAL_INT(2, s_app_message_outbox_send_count);
    mock_outbox_complete(APP_MSG_OK);

    receive_weather("", "", 0);
    app_messaging_request_weather();
    TEST_ASSERT_EQUAL_INT(3, s_app_message_outbox_send_count);
}

void test_nothing_is_sent_while_disconnected(void) {
    // Connection state at launch: no connection event has been received yet
    s_mock_connected = false;
    app_messaging_send_app_ready_and_request_settings();

    TEST_ASSERT_EQUAL_INT(0, s_app_message_outbox_send_count);
    TEST_ASSERT_EQUAL_INT(0, s_mock_active_timer_count);
}

void test_pending_requests_are_sent_once_on_reconnect(void) {
    s_mock_connected = false;
    app_messaging_send_app_ready_and_request_settings();

    // The weather check on reconnect requests an update first
    s_mock_connected = true;
    app_messaging_request_weather();
    app_messaging_connection_changed(true);
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);
    TEST_ASSERT_EQUAL_INT(4, s_mock_outbox_key_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestSettings));
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestWeatherData));

    mock_outbox_complete(APP_MSG_OK);
    app_messaging_connection_changed(true);
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);
    TEST_ASSERT_EQUAL_INT(0, s_mock_active_timer_count);
}

void test_pending_settings_request_is_sent_on_reconnect_without_weather(void) {
    s_mock_connected = false;
    app_messaging_send_app_ready_and_request_settings();

    s_mock_connected = true;
    app_messaging_connection_changed(true);
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestSettings));
}

void test_disconnect_stops_retries_and_reconnect_resets_the_delay(void) {
    app_messaging_send_app_ready_and_request_settings();
    fail_all_attempts(5);
    mock_outbox_complete(APP_MSG_SEND_TIMEOUT);
    TEST_ASSERT_EQUAL_INT(1, s_mock_active_timer_count);
    TEST_ASSERT_EQUAL_UINT32(32 * 1000, s_mock_timer_timeout_ms);

    s_mock_connected = false;
    app_messaging_connection_changed(false);
    TEST_ASSERT_EQUAL_INT(0, s_mock_active_timer_count);

    s_app_message_outbox_send_count = 0;
    s_mock_connected = true;
    app_messaging_connection_changed(true);
    TEST_ASSERT_EQUAL_INT(1, s_app_message_outbox_send_count);
    mock_outbox_complete(APP_MSG_SEND_TIMEOUT);
    TEST_ASSERT_EQUAL_INT(1, s_mock_active_timer_count);
    TEST_ASSERT_EQUAL_UINT32(1000, s_mock_timer_timeout_ms);
}

void test_message_failing_because_of_a_disconnect_is_kept_for_the_reconnect(void) {
    app_messaging_send_app_ready_and_request_settings();
    s_mock_connected = false;
    app_messaging_connection_changed(false);
    mock_outbox_complete(APP_MSG_SEND_TIMEOUT);
    TEST_ASSERT_EQUAL_INT(0, s_mock_active_timer_count);

    s_mock_connected = true;
    app_messaging_connection_changed(true);
    TEST_ASSERT_EQUAL_INT(2, s_app_message_outbox_send_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestSettings));
}

// The phone acknowledges messages that arrive before its JavaScript runs, but nobody answers them
void test_unanswered_requests_are_repeated_when_the_phone_is_ready(void) {
    app_messaging_send_app_ready_and_request_settings();
    app_messaging_request_weather();
    mock_outbox_complete(APP_MSG_OK);
    mock_outbox_complete(APP_MSG_OK);
    TEST_ASSERT_EQUAL_INT(2, s_app_message_outbox_send_count);

    receive_phone_ready();
    TEST_ASSERT_EQUAL_INT(3, s_app_message_outbox_send_count);
    TEST_ASSERT_EQUAL_INT(2, s_mock_outbox_key_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestSettings));
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestWeatherData));
    TEST_ASSERT_FALSE(s_test_settings.InitialSyncDone);
}

void test_answered_requests_are_not_repeated_when_the_phone_is_ready(void) {
    app_messaging_send_app_ready_and_request_settings();
    app_messaging_request_weather();
    mock_outbox_complete(APP_MSG_OK);
    mock_outbox_complete(APP_MSG_OK);

    add_mock_int_tuple(MESSAGE_KEY_ShowSeconds, 1);
    inbox_received_callback(NULL, NULL);
    receive_phone_ready();
    TEST_ASSERT_EQUAL_INT(3, s_app_message_outbox_send_count);
    TEST_ASSERT_EQUAL_INT(1, s_mock_outbox_key_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestWeatherData));
    mock_outbox_complete(APP_MSG_OK);

    receive_weather("", "", 0);
    receive_phone_ready();
    TEST_ASSERT_EQUAL_INT(3, s_app_message_outbox_send_count);
}

void test_phone_ready_sends_a_waiting_retry_immediately(void) {
    app_messaging_send_app_ready_and_request_settings();
    mock_outbox_complete(APP_MSG_SEND_TIMEOUT);
    TEST_ASSERT_EQUAL_INT(1, s_mock_active_timer_count);

    receive_phone_ready();
    TEST_ASSERT_EQUAL_INT(2, s_app_message_outbox_send_count);
    TEST_ASSERT_EQUAL_INT(0, s_mock_active_timer_count);
    TEST_ASSERT_TRUE(mock_outbox_has_key(MESSAGE_KEY_RequestSettings));
}

void test_app_messaging_initialize(void) {
    // Should call app_message_open and return success if mock returns OK
    app_messaging_initialize();
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_app_messaging_send_app_ready);
    RUN_TEST(test_inbox_received_settings_update);
    RUN_TEST(test_inbox_received_row_count_uses_platform_limits);
    RUN_TEST(test_inbox_received_settings_are_sanitized);
    RUN_TEST(test_inbox_received_settings_do_not_wrap);
    RUN_TEST(test_complication_texts_are_forwarded);
    RUN_TEST(test_complication_texts_of_wrong_type_are_ignored);
    RUN_TEST(test_all_config_page_keys_are_known);
    RUN_TEST(test_every_settings_key_changes_its_own_field);
    RUN_TEST(test_unknown_keys_are_no_settings_update);
    RUN_TEST(test_inbox_received_weather_data);
    RUN_TEST(test_weather_data_does_not_use_the_heap);
    RUN_TEST(test_received_weather_is_drawn_and_marked_for_saving);
    RUN_TEST(test_received_settings_are_saved_and_shown);
    RUN_TEST(test_preview_is_shown_but_not_saved);
    RUN_TEST(test_light_is_no_settings_update);
    RUN_TEST(test_inbox_fits_the_largest_message);
    RUN_TEST(test_clear_message_removes_the_forecast);
    RUN_TEST(test_inbox_received_weather_does_not_clear_sync_pending);
    RUN_TEST(test_app_messaging_initialize);
    RUN_TEST(test_settings_request_is_sent_after_the_message_in_flight);
    RUN_TEST(test_failed_settings_request_is_retried_after_a_delay);
    RUN_TEST(test_nothing_is_sent_after_a_failed_begin);
    RUN_TEST(test_weather_and_settings_requests_are_combined);
    RUN_TEST(test_weather_request_gives_up_if_the_phone_does_not_answer);
    RUN_TEST(test_settings_request_gives_up_until_the_phone_is_ready);
    RUN_TEST(test_settings_request_is_repeated_on_reconnect_after_giving_up);
    RUN_TEST(test_weather_is_not_requested_twice_while_waiting_for_the_answer);
    RUN_TEST(test_nothing_is_sent_while_disconnected);
    RUN_TEST(test_pending_requests_are_sent_once_on_reconnect);
    RUN_TEST(test_pending_settings_request_is_sent_on_reconnect_without_weather);
    RUN_TEST(test_disconnect_stops_retries_and_reconnect_resets_the_delay);
    RUN_TEST(test_unanswered_requests_are_repeated_when_the_phone_is_ready);
    RUN_TEST(test_answered_requests_are_not_repeated_when_the_phone_is_ready);
    RUN_TEST(test_phone_ready_sends_a_waiting_retry_immediately);
    RUN_TEST(test_message_failing_because_of_a_disconnect_is_kept_for_the_reconnect);
    return UNITY_END();
}


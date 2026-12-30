#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include <stddef.h>
#include <stdint.h>

// 1. Include the mock pebble.h provided by your test environment.
#include <pebble.h>

// 2. Include the headers and source file to be tested.
#include "../../src/c/settings/clay_settings.h"
#include "../../src/c/settings/clay_settings.c"

// --- Mocks ---
void app_messaging_request_settings() {
    // Mock implementation
}

// --- Test Setup ---
void setUp(void) {
    // The mock_storage_reset() function will be defined in the mock pebble.h
    mock_storage_reset();
}

void tearDown(void) {
}


// --- Tests ---

void test_clay_load_settings_discards_old_version(void) {
    mock_storage_set_version(9);

    ClaySettings old_settings;
    memset(&old_settings, 0, sizeof(ClaySettings));
    old_settings.LowBatteryThreshold = 20;
    old_settings.InitialSyncDone = true;
    mock_storage_set_data(&old_settings, sizeof(ClaySettings));

    // Act
    ClaySettings *loaded_settings = clay_load_settings();

    // Assert: the defaults are used until the phone has sent the settings again
    TEST_ASSERT_EQUAL_INT(30, loaded_settings->LowBatteryThreshold);
    TEST_ASSERT_FALSE(loaded_settings->InitialSyncDone);
}

void test_clay_load_settings_with_valid_version(void) {
    // Arrange: Simulate current version data exists
    mock_storage_set_version(SETTINGS_VERSION);

    ClaySettings *saved_settings = clay_reset_to_default_settings(clay_get_settings());
    saved_settings->LayoutRowCount = layout_row_count_max_for_platform();
    saved_settings->ShowSeconds = true;
    clay_save_settings(saved_settings);

    // Act
    ClaySettings *loaded_settings = clay_load_settings();

    // Assert: Check that settings were loaded from storage
    TEST_ASSERT_EQUAL_INT(layout_row_count_max_for_platform(), loaded_settings->LayoutRowCount);
    TEST_ASSERT_TRUE(loaded_settings->ShowSeconds);
}

void test_clay_load_settings_detects_version_change_and_resets_sync(void) {
    mock_storage_set_version(SETTINGS_VERSION);

    ClaySettings *saved_settings = clay_reset_to_default_settings(clay_get_settings());
    saved_settings->InitialSyncDone = true;
    clay_save_settings(saved_settings);

    // Set stored version to a different value
    persist_write_string(PERSIST_KEY_APP_VERSION, "1.0.0-old");

    // Act
    ClaySettings *loaded_settings = clay_load_settings();

    // Assert
    TEST_ASSERT_FALSE(loaded_settings->InitialSyncDone);

    char stored_version[64] = {0};
    persist_read_string(PERSIST_KEY_APP_VERSION, stored_version, sizeof(stored_version));
    TEST_ASSERT_EQUAL_STRING(WF_APP_VERSION, stored_version);
}

void test_clay_load_settings_retains_sync_when_version_is_same(void) {
    mock_storage_set_version(SETTINGS_VERSION);

    ClaySettings *saved_settings = clay_reset_to_default_settings(clay_get_settings());
    saved_settings->InitialSyncDone = true;
    clay_save_settings(saved_settings);

    // Set stored version to the current version
    persist_write_string(PERSIST_KEY_APP_VERSION, WF_APP_VERSION);

    // Act
    ClaySettings *loaded_settings = clay_load_settings();

    // Assert
    TEST_ASSERT_TRUE(loaded_settings->InitialSyncDone);
}

void test_clay_save_settings_does_not_reset_in_memory_settings(void) {
    ClaySettings *settings = clay_get_settings();
    clay_reset_to_default_settings(settings);

    // Modify theme and a color to represent a custom theme transmission
    strcpy(settings->ThemeValue, THEME_CUSTOM_STR);
    settings->BackgroundColor = GColorRed;

    // Save settings
    clay_save_settings(settings);

    // Assert: In-memory settings should retain the customized values
    TEST_ASSERT_EQUAL_STRING(THEME_CUSTOM_STR, settings->ThemeValue);
    TEST_ASSERT_EQUAL_UINT8(GColorRed.argb, settings->BackgroundColor.argb);

    // Load settings from storage
    ClaySettings *loaded = clay_load_settings();

    // Assert: Loaded settings should also contain the customized values
    TEST_ASSERT_EQUAL_STRING(THEME_CUSTOM_STR, loaded->ThemeValue);
    TEST_ASSERT_EQUAL_UINT8(GColorRed.argb, loaded->BackgroundColor.argb);
}

// The config page is the authority for default values
#define CONFIG_PAGE_PATH "src/js-config/configPage.js"
static char s_config_page[65536];

// Copies the raw default value of a config page item, e.g. `60`, `true` or `0xFFFFFF`
static const char *config_page_default(const char *message_key) {
    static char value[32];
    char needle[96];
    snprintf(needle, sizeof(needle), "\"messageKey\": \"%s\"", message_key);
    const char *item = strstr(s_config_page, needle);
    TEST_ASSERT_NOT_NULL_MESSAGE(item, message_key);

    const char *next_item = strstr(item + 1, "\"messageKey\"");
    const char *name = "\"defaultValue\":";
#if defined(PBL_PLATFORM_EMERY)
    const char *platform = "\"emery\":";
#elif defined(PBL_PLATFORM_GABBRO)
    const char *platform = "\"gabbro\":";
#else
    const char *platform = NULL;
#endif
    const char *platform_defaults = strstr(item, "\"platformDefaultValues\":");
    if (platform && platform_defaults && (next_item == NULL || platform_defaults < next_item)) {
        const char *platform_default = strstr(platform_defaults, platform);
        if (platform_default && platform_default < strchr(platform_defaults, '}')) name = platform;
    }
    const char *start = strstr(item, name);
    TEST_ASSERT_NOT_NULL_MESSAGE(start, message_key);
    TEST_ASSERT_TRUE_MESSAGE(next_item == NULL || start < next_item, message_key);

    start += strlen(name);
    start += strspn(start, " \"");
    const size_t length = strcspn(start, "\",}\n");
    TEST_ASSERT_LESS_THAN_MESSAGE(sizeof(value), length, message_key);
    memcpy(value, start, length);
    value[length] = '\0';
    return value;
}

static int config_page_int(const char *message_key) {
    const char *value = config_page_default(message_key);
    if (strcmp(value, "true") == 0) return 1;
    if (strcmp(value, "false") == 0) return 0;
    return atoi(value);
}

// Same conversion as the SDK's GColorFromHEX()
static uint8_t config_page_color(const char *message_key) {
    const long hex = strtol(config_page_default(message_key), NULL, 16);
    return 0b11000000 | ((hex >> 22) & 3) << 4 | ((hex >> 14) & 3) << 2 | ((hex >> 6) & 3);
}

#define ASSERT_DEFAULT_INT(field, key) \
    TEST_ASSERT_EQUAL_INT_MESSAGE(config_page_int(key), settings->field, key)
#define ASSERT_DEFAULT_COLOR(field) \
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(config_page_color(#field), settings->field.argb, #field)

static ClaySettings *load_defaults_and_config_page(void) {
    FILE *file = fopen(CONFIG_PAGE_PATH, "r");
    TEST_ASSERT_NOT_NULL_MESSAGE(file, "The tests have to run in the repository root");
    const size_t length = fread(s_config_page, 1, sizeof(s_config_page) - 1, file);
    fclose(file);
    TEST_ASSERT_LESS_THAN_MESSAGE(sizeof(s_config_page) - 1, length, "s_config_page is too small");
    s_config_page[length] = '\0';
    return clay_reset_to_default_settings(clay_get_settings());
}

void test_clay_default_values_match_config_page(void) {
    const ClaySettings *settings = load_defaults_and_config_page();

    TEST_ASSERT_EQUAL_STRING(config_page_default("Theme"), settings->ThemeValue);

    // Limited by the platform
    TEST_ASSERT_EQUAL_INT(
        clamp_layout_row_count(config_page_int("LayoutRowCount")), settings->LayoutRowCount
    );
    ASSERT_DEFAULT_INT(RowWidgets[0], "Row0Widget");
    ASSERT_DEFAULT_INT(RowWidgets[1], "Row1Widget");
    ASSERT_DEFAULT_INT(RowWidgets[2], "Row2Widget");
    ASSERT_DEFAULT_INT(RowWidgets[3], "Row3Widget");
    ASSERT_DEFAULT_INT(RowWidgets[4], "Row4Widget");
    ASSERT_DEFAULT_INT(RowWidgets[5], "Row5Widget");
    ASSERT_DEFAULT_INT(RowWidgets[6], "Row6Widget");

    ASSERT_DEFAULT_INT(ShowSeconds, "ShowSeconds");
    ASSERT_DEFAULT_INT(ShowYear, "ShowYear");
    ASSERT_DEFAULT_INT(ShowWeekdayAbbreviation, "ShowWeekdayAbbreviation");
    ASSERT_DEFAULT_INT(WeekdayAbbreviationUppercase, "WeekdayAbbreviationUppercase");
    ASSERT_DEFAULT_INT(DateZeroPadding, "DateZeroPadding");

    ASSERT_DEFAULT_INT(WeatherUseSimulation, "WeatherUseSimulation");
    ASSERT_DEFAULT_INT(WeatherUseApparentTemp, "WeatherUseApparentTemp");
    ASSERT_DEFAULT_INT(WeatherSlot1, "WeatherSlot1");
    ASSERT_DEFAULT_INT(WeatherSlot2, "WeatherSlot2");
    ASSERT_DEFAULT_INT(WeatherSlot3, "WeatherSlot3");
    ASSERT_DEFAULT_INT(SliderWeatherForecastPreviewHoursCount, "SliderWeatherForecastPreviewHoursCount");
    ASSERT_DEFAULT_INT(WeatherUpdateIntervalMinutes, "WeatherUpdateIntervalMinutes");

    ASSERT_DEFAULT_INT(LowBatteryThreshold, "LowBatteryThreshold");
    ASSERT_DEFAULT_INT(BatteryWidth, "BatteryWidth");
    ASSERT_DEFAULT_INT(DotRings[0], "DotRing");
    ASSERT_DEFAULT_INT(DotRings[1], "DotRing2");
    ASSERT_DEFAULT_INT(DotRings[2], "DotRing3");
    ASSERT_DEFAULT_INT(StepGoal, "StepGoal");
    ASSERT_DEFAULT_INT(DateFormat, "DateFormat");
    ASSERT_DEFAULT_INT(TemperatureUnit, "TemperatureUnit");
    ASSERT_DEFAULT_INT(TimeFont, "TimeFont");
    ASSERT_DEFAULT_INT(ThemeContrast, "ThemeContrast");
    ASSERT_DEFAULT_INT(ThemeIntensity, "ThemeIntensity");

    ASSERT_DEFAULT_INT(DigitWidth, "SliderDigitWidth");
    ASSERT_DEFAULT_INT(DotWidth, "SliderDotWidth");
    ASSERT_DEFAULT_INT(DotHeight, "SliderDotHeight");
    ASSERT_DEFAULT_INT(DotHorizontalGap, "SliderDotHorizontalGap");
    ASSERT_DEFAULT_INT(DotVerticalGap, "SliderDotVerticalGap");
    ASSERT_DEFAULT_INT(DotAutoScale, "ToggleDotAutoScale");
    TEST_ASSERT_EQUAL_FLOAT(config_page_int("SliderDotScaleFactorPercent") / 100.0f, settings->DotScaleFactor);
    TEST_ASSERT_EQUAL_FLOAT(config_page_int("SliderTimeRowRatioPercent") / 100.0f, settings->TimeRowRatio);
}

void test_clay_default_colors_match_config_page(void) {
    const ClaySettings *settings = load_defaults_and_config_page();

    ASSERT_DEFAULT_COLOR(BackgroundColor);
    ASSERT_DEFAULT_COLOR(TimeTextColor);
    ASSERT_DEFAULT_COLOR(DateTextColor);
    ASSERT_DEFAULT_COLOR(WeekdayTextColor);
    ASSERT_DEFAULT_COLOR(DateSeparatorColor);
    ASSERT_DEFAULT_COLOR(BatteryFrameColor);
    ASSERT_DEFAULT_COLOR(BatteryFillColor);
    ASSERT_DEFAULT_COLOR(BatteryLowColor);
    ASSERT_DEFAULT_COLOR(WeatherTextColor);
    ASSERT_DEFAULT_COLOR(WeatherMaxTempColor);
    ASSERT_DEFAULT_COLOR(WeatherCurrentTempColor);
    ASSERT_DEFAULT_COLOR(WeatherMinTempColor);
    ASSERT_DEFAULT_COLOR(WeatherAxisTickColor);
    ASSERT_DEFAULT_COLOR(WeatherIndicatorColor);
    ASSERT_DEFAULT_COLOR(WeatherSeparatorColor);
    ASSERT_DEFAULT_COLOR(StepcountTextColor);
    ASSERT_DEFAULT_COLOR(HeartrateTextColor);
    ASSERT_DEFAULT_COLOR(ComplicationTextColor);
#if defined(PBL_COLOR)
    ASSERT_DEFAULT_COLOR(ForecastTempColorM10);
    ASSERT_DEFAULT_COLOR(ForecastTempColor0);
    ASSERT_DEFAULT_COLOR(ForecastTempColor10);
    ASSERT_DEFAULT_COLOR(ForecastTempColor20);
    ASSERT_DEFAULT_COLOR(ForecastTempColor30);
    ASSERT_DEFAULT_COLOR(ForecastTempColor40);
    ASSERT_DEFAULT_COLOR(ForecastRainColor0);
    ASSERT_DEFAULT_COLOR(ForecastRainColor3);
    ASSERT_DEFAULT_COLOR(ForecastRainColor10);
    ASSERT_DEFAULT_COLOR(ForecastRainColor50);
    ASSERT_DEFAULT_COLOR(ForecastRainColor100);
#endif
}

void test_clay_sanitize_falls_back_to_default_update_interval(void) {
    ClaySettings *settings = clay_reset_to_default_settings(clay_get_settings());
    const int default_interval = settings->WeatherUpdateIntervalMinutes;

    settings->WeatherUpdateIntervalMinutes = 0;
    clay_sanitize_settings(settings);
    TEST_ASSERT_EQUAL_INT(default_interval, settings->WeatherUpdateIntervalMinutes);
}

void test_stored_settings_layout_is_unchanged(void) {
    // The struct is persisted as it is. If this fails, bump SETTINGS_VERSION and adjust the numbers.
#if defined(PBL_COLOR)
    const int forecast_colors = 11;
#else
    const int forecast_colors = 0;
#endif
    TEST_ASSERT_EQUAL_INT(36, SETTINGS_VERSION);
    TEST_ASSERT_EQUAL_INT(69 + forecast_colors, sizeof(ClaySettings));
    TEST_ASSERT_EQUAL_INT(18 + forecast_colors, offsetof(ClaySettings, DotScaleFactor));
    TEST_ASSERT_EQUAL_INT(36 + forecast_colors, offsetof(ClaySettings, LayoutRowCount));
    TEST_ASSERT_EQUAL_INT(37 + forecast_colors, offsetof(ClaySettings, RowWidgets[0]));
    TEST_ASSERT_EQUAL_INT(43 + forecast_colors, offsetof(ClaySettings, RowWidgets[6]));
    TEST_ASSERT_EQUAL_INT(44 + forecast_colors, offsetof(ClaySettings, SliderWeatherForecastPreviewHoursCount));
    TEST_ASSERT_EQUAL_INT(46 + forecast_colors, offsetof(ClaySettings, ThemeValue));
    TEST_ASSERT_EQUAL_INT(56 + forecast_colors, offsetof(ClaySettings, DotRings));
    TEST_ASSERT_EQUAL_INT(59 + forecast_colors, offsetof(ClaySettings, StepGoal));
    TEST_ASSERT_EQUAL_INT(61 + forecast_colors, offsetof(ClaySettings, DateFormat));
    TEST_ASSERT_EQUAL_INT(62 + forecast_colors, offsetof(ClaySettings, TemperatureUnit));
    TEST_ASSERT_EQUAL_INT(63 + forecast_colors, offsetof(ClaySettings, TimeFont));
    TEST_ASSERT_EQUAL_INT(64 + forecast_colors, offsetof(ClaySettings, ShowSeconds));
    TEST_ASSERT_EQUAL_INT(65 + forecast_colors, offsetof(ClaySettings, ThemeContrast));
    TEST_ASSERT_EQUAL_INT(66 + forecast_colors, offsetof(ClaySettings, ThemeIntensity));

    ClaySettings settings = {.ShowYear = true, .InitialSyncDone = true};
    TEST_ASSERT_EQUAL_HEX8(0x01, ((const uint8_t *) &settings)[67 + forecast_colors]);
    TEST_ASSERT_EQUAL_HEX8(0x01, ((const uint8_t *) &settings)[68 + forecast_colors]);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_stored_settings_layout_is_unchanged);
    RUN_TEST(test_clay_load_settings_discards_old_version);
    RUN_TEST(test_clay_load_settings_with_valid_version);
    RUN_TEST(test_clay_default_values_match_config_page);
    RUN_TEST(test_clay_default_colors_match_config_page);
    RUN_TEST(test_clay_sanitize_falls_back_to_default_update_interval);
    RUN_TEST(test_clay_load_settings_detects_version_change_and_resets_sync);
    RUN_TEST(test_clay_load_settings_retains_sync_when_version_is_same);
    RUN_TEST(test_clay_save_settings_does_not_reset_in_memory_settings);
    return UNITY_END();
}
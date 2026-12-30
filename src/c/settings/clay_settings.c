#include <pebble.h>
#include "clay_settings.h"
#include "../generated/version.h"

#ifdef WF_EMULATOR
const char *THEME_DEFAULT = THEME_DARK_STR;
#else
const char *THEME_DEFAULT = THEME_LIGHT_STR;
#endif

#if defined(PBL_PLATFORM_EMERY)
#define DEFAULT_TIME_ROW_RATIO 1.3f
#else
#define DEFAULT_TIME_ROW_RATIO 1.2f
#endif

static const uint8_t DEFAULT_ROW_WIDGETS[WATCH_LAYOUT_MAX_ROWS] = {
    WIDGET_WEATHER_FORECAST,
    WIDGET_WEATHER,
    WIDGET_TIME,
    WIDGET_DATE,
#if defined(PBL_PLATFORM_GABBRO) || defined(PBL_PLATFORM_EMERY)
    WIDGET_STEPS_OR_HEARTRATE, // the ring shows the battery on gabbro, and row 6 on emery
#else
    WIDGET_BATTERY_BAR,
#endif
#if defined(PBL_PLATFORM_EMERY)
    WIDGET_BATTERY_BAR,
#else
    WIDGET_STEPS_OR_HEARTRATE,
#endif
    WIDGET_HEARTRATE,
};

// An instance of the struct
static ClaySettings s_settings;

void clay_log_settings_debug(const char *context_label, ClaySettings *settings) {
    const char *label = context_label ? context_label : "settings";

    APP_LOG(
        APP_LOG_LEVEL_DEBUG,
        "%s theme=%s show_seconds=%d show_year=%d show_weekday=%d weekday_upper=%d date_zero_padding=%d date_format=%d am_pm=%d time_font=%d contrast=%d intensity=%d",
        label,
        settings->ThemeValue,
        settings->ShowSeconds,
        settings->ShowYear,
        settings->ShowWeekdayAbbreviation,
        settings->WeekdayAbbreviationUppercase,
        settings->DateZeroPadding,
        settings->DateFormat,
        settings->ShowAmPm,
        settings->TimeFont,
        settings->ThemeContrast,
        settings->ThemeIntensity
    );

    APP_LOG(
        APP_LOG_LEVEL_DEBUG,
        "%s colors bg=%lu time=%lu date=%lu weekday=%lu separator=%lu weather=%lu max=%lu cur=%lu min=%lu tick=%lu ind=%lu weather_sep=%lu step=%lu hr=%lu complication=%lu bat_low=%lu",
        label,
        (unsigned long) settings->BackgroundColor.argb,
        (unsigned long) settings->TimeTextColor.argb,
        (unsigned long) settings->DateTextColor.argb,
        (unsigned long) settings->WeekdayTextColor.argb,
        (unsigned long) settings->DateSeparatorColor.argb,
        (unsigned long) settings->WeatherTextColor.argb,
        (unsigned long) settings->WeatherMaxTempColor.argb,
        (unsigned long) settings->WeatherCurrentTempColor.argb,
        (unsigned long) settings->WeatherMinTempColor.argb,
        (unsigned long) settings->WeatherAxisTickColor.argb,
        (unsigned long) settings->WeatherIndicatorColor.argb,
        (unsigned long) settings->WeatherSeparatorColor.argb,
        (unsigned long) settings->StepcountTextColor.argb,
        (unsigned long) settings->HeartrateTextColor.argb,
        (unsigned long) settings->ComplicationTextColor.argb,
        (unsigned long) settings->BatteryLowColor.argb
    );

#if defined(PBL_COLOR)
    APP_LOG(
        APP_LOG_LEVEL_DEBUG,
        "%s forecast colors temp: m10=%lu 0=%lu 10=%lu 20=%lu 30=%lu 40=%lu rain: 0=%lu 3=%lu 10=%lu 50=%lu 100=%lu",
        label,
        (unsigned long) settings->ForecastTempColorM10.argb,
        (unsigned long) settings->ForecastTempColor0.argb,
        (unsigned long) settings->ForecastTempColor10.argb,
        (unsigned long) settings->ForecastTempColor20.argb,
        (unsigned long) settings->ForecastTempColor30.argb,
        (unsigned long) settings->ForecastTempColor40.argb,
        (unsigned long) settings->ForecastRainColor0.argb,
        (unsigned long) settings->ForecastRainColor3.argb,
        (unsigned long) settings->ForecastRainColor10.argb,
        (unsigned long) settings->ForecastRainColor50.argb,
        (unsigned long) settings->ForecastRainColor100.argb
    );
#endif

    APP_LOG(
        APP_LOG_LEVEL_DEBUG,
        "%s battery threshold: %d width: %d",
        label,
        settings->LowBatteryThreshold,
        settings->BatteryWidth
    );

    APP_LOG(
        APP_LOG_LEVEL_DEBUG,
        "%s weather slots: %d, %d, %d",
        label,
        settings->WeatherSlot1,
        settings->WeatherSlot2,
        settings->WeatherSlot3
    );

    APP_LOG(
        APP_LOG_LEVEL_DEBUG,
        "%s dotted digit_w=%d dot_w=%d dot_h=%d gap_h=%d gap_v=%d auto_scale=%d scale=%.2f",
        label,
        settings->DigitWidth,
        settings->DotWidth,
        settings->DotHeight,
        settings->DotHorizontalGap,
        settings->DotVerticalGap,
        settings->DotAutoScale,
        (double) settings->DotScaleFactor
    );

    APP_LOG(
        APP_LOG_LEVEL_DEBUG,
        "%s layout rows=%d r0=%d r1=%d r2=%d r3=%d r4=%d r5=%d r6=%d",
        label,
        settings->LayoutRowCount,
        settings->RowWidgets[0],
        settings->RowWidgets[1],
        settings->RowWidgets[2],
        settings->RowWidgets[3],
        settings->RowWidgets[4],
        settings->RowWidgets[5],
        settings->RowWidgets[6]
    );

    APP_LOG(
        APP_LOG_LEVEL_DEBUG,
        "%s weather_simulation=%d apparent_temp=%d forecast_preview_hours=%d update_interval_mins=%d dot_rings=%d,%d,%d step_goal=%d temperature_unit=%d time_ratio=%.2f",
        label,
        settings->WeatherUseSimulation,
        settings->WeatherUseApparentTemp,
        settings->SliderWeatherForecastPreviewHoursCount,
        settings->WeatherUpdateIntervalMinutes,
        settings->DotRings[0],
        settings->DotRings[1],
        settings->DotRings[2],
        settings->StepGoal,
        settings->TemperatureUnit,
        (double) settings->TimeRowRatio
    );
}

static int layout_row_count_max_for_platform() {
#ifdef PBL_PLATFORM_EMERY
    return 7;
#else
    return 5;
#endif
}

static int clamp_layout_row_count(const int requested_row_count) {
    const int min_row_count = WATCH_LAYOUT_MIN_ROWS;
    const int max_row_count = layout_row_count_max_for_platform();

    if (requested_row_count < min_row_count) {
        return min_row_count;
    }
    if (requested_row_count > max_row_count) {
        return max_row_count;
    }
    return requested_row_count;
}

ClaySettings *clay_sanitize_settings(ClaySettings *settings) {
    if (settings->DigitWidth < 3 || settings->DigitWidth > 5) {
        settings->DigitWidth = 4;
    }

    if (settings->LowBatteryThreshold > 30) {
        settings->LowBatteryThreshold = 30;
    }

    if (settings->BatteryWidth < 1 || settings->BatteryWidth > 100) {
        settings->BatteryWidth = 100;
    }

    if (settings->DotWidth < 1 || settings->DotWidth > 5) settings->DotWidth = 3;
    if (settings->DotHeight < 1 || settings->DotHeight > 5) settings->DotHeight = 3;
    if (settings->DotHorizontalGap < 1 || settings->DotHorizontalGap > 5) settings->DotHorizontalGap = 3;
    if (settings->DotVerticalGap < 1 || settings->DotVerticalGap > 5) settings->DotVerticalGap = 3;

    if (settings->DotScaleFactor <= 0.0f || settings->DotScaleFactor > 4.0f) {
        settings->DotScaleFactor = 1.0f;
    }
    settings->DotAutoScale = settings->DotAutoScale ? true : false;

    settings->LayoutRowCount = clamp_layout_row_count(settings->LayoutRowCount);

    for (int i = 0; i < WATCH_LAYOUT_MAX_ROWS; i++) {
        if (settings->RowWidgets[i] >= WIDGET_COUNT) settings->RowWidgets[i] = DEFAULT_ROW_WIDGETS[i];
    }

    if (settings->SliderWeatherForecastPreviewHoursCount < 1 || settings->SliderWeatherForecastPreviewHoursCount > 24) {
        settings->SliderWeatherForecastPreviewHoursCount = 6;
    }

    if (settings->WeatherUpdateIntervalMinutes < 15 || settings->WeatherUpdateIntervalMinutes > 180) {
        settings->WeatherUpdateIntervalMinutes = 60;
    }

    if (settings->WeatherSlot1 > 3) settings->WeatherSlot1 = 2;
    if (settings->WeatherSlot2 > 3) settings->WeatherSlot2 = 1;
    if (settings->WeatherSlot3 > 3) settings->WeatherSlot3 = 3;

    for (int i = 0; i < DOT_RING_MAX_COUNT; i++) {
        if (settings->DotRings[i] > DOT_RING_SECONDS) settings->DotRings[i] = DOT_RING_OFF;
    }
    if (settings->StepGoal < 1000 || settings->StepGoal > 30000) settings->StepGoal = 10000;
    if (settings->DateFormat > DATE_FORMAT_DAY_MONTH) settings->DateFormat = DATE_FORMAT_DAY_MONTH_DOTS;
    if (settings->TemperatureUnit > TEMPERATURE_UNIT_FAHRENHEIT) settings->TemperatureUnit = TEMPERATURE_UNIT_CELSIUS;
    if (settings->ShowSeconds > SECONDS_ON_MOVEMENT) settings->ShowSeconds = SECONDS_OFF;
    if (settings->TimeFont > TIME_FONT_LECO) settings->TimeFont = TIME_FONT_LECO;
    if (settings->ThemeContrast < 1 || settings->ThemeContrast > 3) settings->ThemeContrast = 1;
    if (settings->ThemeIntensity < 1 || settings->ThemeIntensity > 5) settings->ThemeIntensity = 3;

    if (settings->TimeRowRatio < 0.5f || settings->TimeRowRatio > 3.0f) {
        settings->TimeRowRatio = DEFAULT_TIME_ROW_RATIO;
    }

    return settings;
}

// Initialize the default settings
// Note: src/js-config/configPage.js is the authority for these values, keep them in sync! The only exception is the
//   theme in emulator builds, see THEME_DEFAULT.
static ClaySettings *clay_reset_to_default_settings(ClaySettings *settings) {
    // The colors are only used by the CUSTOM theme, the colors of LIGHT and DARK are defined in theme.c,
    // and the ones of the presets in theme_presets.c.
    // TODO: consider different defaults for hardware that doesn't support color. Although I wonder how useful the
    //   weather forecast layer can be on a watch that doesn't support color...
    settings->BackgroundColor = GColorBlack;

    // Time Layer
    settings->TimeTextColor = GColorWhite;
    // Date Layer
    settings->DateTextColor = GColorWhite;
    settings->WeekdayTextColor = GColorRajah;
    settings->DateSeparatorColor = GColorLightGray;

    // Battery Bar Layer
    settings->BatteryFrameColor = GColorWhite;
    settings->BatteryFillColor = GColorPastelYellow;
    settings->BatteryLowColor = GColorRed;

    // Weather Layer
    settings->WeatherTextColor = GColorWhite;
    settings->WeatherMaxTempColor = GColorRed;
    settings->WeatherCurrentTempColor = GColorWhite;
    settings->WeatherMinTempColor = GColorVividCerulean;
    settings->WeatherAxisTickColor = GColorDarkGray;
    settings->WeatherIndicatorColor = GColorLightGray;
    settings->WeatherSeparatorColor = GColorLightGray;

    // Forecast Graph Colors
#if defined(PBL_COLOR)
    settings->ForecastTempColorM10 = GColorCobaltBlue;
    settings->ForecastTempColor0 = GColorVividCerulean;
    settings->ForecastTempColor10 = GColorGreen;
    settings->ForecastTempColor20 = GColorChromeYellow;
    settings->ForecastTempColor30 = GColorOrange;
    settings->ForecastTempColor40 = GColorRed;

    settings->ForecastRainColor0 = GColorLightGray;
    settings->ForecastRainColor3 = GColorVividCerulean;
    settings->ForecastRainColor10 = GColorCobaltBlue;
    settings->ForecastRainColor50 = GColorBlue;
    settings->ForecastRainColor100 = GColorOxfordBlue;
#endif

    settings->WeatherSlot1 = 2; // Max
    settings->WeatherSlot2 = 1; // Current
    settings->WeatherSlot3 = 3; // Min

    // Stepcount layer
    settings->StepcountTextColor = GColorMintGreen;

    // Heartrate layer
    settings->HeartrateTextColor = GColorBrilliantRose;

    // Complication layer
    settings->ComplicationTextColor = GColorCeleste;

    settings->ShowYear = false;
    settings->ShowSeconds = SECONDS_OFF;
    settings->ShowWeekdayAbbreviation = false;
    settings->WeekdayAbbreviationUppercase = false;
    settings->DateZeroPadding = true;
    strcpy(settings->ThemeValue, THEME_DEFAULT);

    settings->DigitWidth = 4;
    settings->LowBatteryThreshold = 30;
    settings->BatteryWidth = 100;

    settings->DotWidth = 3;
    settings->DotHeight = 3;
    settings->DotHorizontalGap = 3;
    settings->DotVerticalGap = 3;
    settings->DotScaleFactor = 1.0f;
    settings->DotAutoScale = true;

    settings->LayoutRowCount = clamp_layout_row_count(6);

    memcpy(settings->RowWidgets, DEFAULT_ROW_WIDGETS, sizeof(settings->RowWidgets));

    settings->WeatherUseSimulation = false;
    settings->WeatherUseApparentTemp = true;
    settings->SliderWeatherForecastPreviewHoursCount = 6;
    settings->WeatherUpdateIntervalMinutes = 60;

    settings->DotRings[0] = DOT_RING_BATTERY;
    settings->DotRings[1] = DOT_RING_OFF;
    settings->DotRings[2] = DOT_RING_OFF;
    settings->StepGoal = 10000;

    settings->ShowAmPm = false;
    settings->DateFormat = DATE_FORMAT_DAY_MONTH_DOTS;
    settings->TemperatureUnit = TEMPERATURE_UNIT_CELSIUS;
    settings->TimeFont = TIME_FONT_LECO;
    settings->ThemeContrast = 1;
    settings->ThemeIntensity = 3;

    settings->InitialSyncDone = false;
    settings->TimeRowRatio = DEFAULT_TIME_ROW_RATIO;

    return settings;
}

ClaySettings *clay_get_settings() {
    return &s_settings;
}

bool clay_layout_contains(const WidgetId widget) {
    for (int i = 0; i < s_settings.LayoutRowCount && i < WATCH_LAYOUT_MAX_ROWS; i++) {
        if (s_settings.RowWidgets[i] == widget) {
            return true;
        }
    }
    return false;
}

static ClaySettings *clay_delete_saved_settings() {
    persist_delete(SETTINGS_KEY);
    persist_delete(SETTINGS_VERSION_KEY);
    persist_delete(PERSIST_KEY_APP_VERSION);
    return clay_reset_to_default_settings(clay_get_settings());
}

static ClaySettings *internal_load_settings() {
    // Start out with the default settings
    ClaySettings *settings = clay_get_settings();
    settings = clay_reset_to_default_settings(settings);

    // Migrate/reset settings when the struct layout changes across versions.
    if (!persist_exists(SETTINGS_VERSION_KEY) ||
        persist_read_int(SETTINGS_VERSION_KEY) != SETTINGS_VERSION) {
        APP_LOG(
            APP_LOG_LEVEL_INFO,
            "Settings version mismatch: %d != %d. Deleting old settings and requesting new ones.",
            persist_read_int(SETTINGS_VERSION_KEY), SETTINGS_VERSION
        );
        clay_delete_saved_settings();
        return settings;
    }

    // attempt to load the persisted data
    if (persist_exists(SETTINGS_KEY)) {
        const int bytes = persist_read_data(SETTINGS_KEY, settings, sizeof(*settings));
        if (bytes != sizeof(*settings)) {
            APP_LOG(APP_LOG_LEVEL_WARNING, "Could not read settings, using defaults.");
            clay_delete_saved_settings();
            return settings;
        }
    }

    // settings now contains the persisted data
    settings = clay_sanitize_settings(settings);

    // Check if the watchface has been updated/rebuilt.
    char stored_version[64] = {0};
    if (persist_exists(PERSIST_KEY_APP_VERSION)) {
        persist_read_string(PERSIST_KEY_APP_VERSION, stored_version, sizeof(stored_version));
    }

    if (strcmp(stored_version, WF_APP_VERSION) != 0) {
        APP_LOG(
            APP_LOG_LEVEL_INFO,
            "App version change detected: '%s' -> '%s'. Resetting InitialSyncDone to request settings from phone.",
            stored_version, WF_APP_VERSION
        );
        settings->InitialSyncDone = false;
        clay_save_settings(settings);
    }

    clay_log_settings_debug("loaded persisted settings", settings);
    return settings;
}

// Read settings from persistent storage
ClaySettings *clay_load_settings() {
    ClaySettings *settings = internal_load_settings();
    s_settings = *settings;
    return settings;
}

ClaySettings *clay_save_settings(ClaySettings *settings) {
    // save ClaySettings struct to persistent storage
    persist_write_int(SETTINGS_VERSION_KEY, SETTINGS_VERSION);
    persist_write_data(SETTINGS_KEY, settings, sizeof(ClaySettings));
    persist_write_string(PERSIST_KEY_APP_VERSION, WF_APP_VERSION);

    return settings;
}

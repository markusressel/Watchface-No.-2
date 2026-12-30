#pragma once

#include <pebble.h>
#include <stdbool.h>
#include "persist_keys.h"
#include "widget_id.h"

// Persistent storage key
#define SETTINGS_KEY PERSIST_KEY_SETTINGS
#define SETTINGS_VERSION_KEY PERSIST_KEY_SETTINGS_VERSION
#define SETTINGS_VERSION 36

// Theme Values
#define THEME_LIGHT_STR "LIGHT"
#define THEME_DARK_STR "DARK"
#define THEME_CUSTOM_STR "CUSTOM"

// What the ring of dots on round screens shows
typedef enum DotRingContent {
    DOT_RING_OFF = 0,
    DOT_RING_BATTERY = 1,
    DOT_RING_STEPS = 2, // progress to the step goal
    DOT_RING_SECONDS = 3,
} DotRingContent;

// Part of the stored settings: bump SETTINGS_VERSION when changing it.
#define DOT_RING_MAX_COUNT 3

// Order of the day and the month
typedef enum DateFormat {
    DATE_FORMAT_DAY_MONTH_DOTS = 0, // 27.12
    DATE_FORMAT_MONTH_DAY = 1, // 12/27
    DATE_FORMAT_DAY_MONTH = 2, // 27/12
} DateFormat;

typedef enum TemperatureUnit {
    TEMPERATURE_UNIT_CELSIUS = 0,
    TEMPERATURE_UNIT_FAHRENHEIT = 1,
} TemperatureUnit;

// What the time is drawn with. All other rows always use dots.
typedef enum TimeFont {
    TIME_FONT_DOTS = 0,
    TIME_FONT_JETBRAINS_MONO = 1, // ExtraBold, its strokes are about as thick as the dots
    TIME_FONT_LECO = 2, // part of the firmware
} TimeFont;

// When the seconds are shown. 0 and 1 are the values of the former on/off setting.
typedef enum SecondsMode {
    SECONDS_OFF = 0,
    SECONDS_ALWAYS = 1,
    SECONDS_ON_MOVEMENT = 2, // for a few seconds after moving the wrist or tapping the watch
} SecondsMode;

// Minimum number of rows supported.
#define WATCH_LAYOUT_MIN_ROWS 5
// Maximum number of rows supported. The actual number may be lower based on hardware.
// Part of the stored settings: bump SETTINGS_VERSION when changing it.
#define WATCH_LAYOUT_MAX_ROWS 7

// Define our settings struct
typedef struct ClaySettings {
    GColor BackgroundColor;
    GColor TimeTextColor;
    GColor DateTextColor;
    GColor WeekdayTextColor;
    GColor DateSeparatorColor;
    GColor BatteryFrameColor;
    GColor BatteryFillColor;
    GColor BatteryLowColor;
    GColor WeatherTextColor;
    GColor WeatherMaxTempColor;
    GColor WeatherCurrentTempColor;
    GColor WeatherMinTempColor;
    GColor WeatherAxisTickColor;
    GColor WeatherIndicatorColor;
    GColor WeatherSeparatorColor;
#if defined(PBL_COLOR)
    GColor ForecastTempColorM10;
    GColor ForecastTempColor0;
    GColor ForecastTempColor10;
    GColor ForecastTempColor20;
    GColor ForecastTempColor30;
    GColor ForecastTempColor40;
    GColor ForecastRainColor0;
    GColor ForecastRainColor3;
    GColor ForecastRainColor10;
    GColor ForecastRainColor50;
    GColor ForecastRainColor100;
#endif
    GColor StepcountTextColor;
    GColor HeartrateTextColor;
    GColor ComplicationTextColor;
    float DotScaleFactor;
    float TimeRowRatio;
    uint8_t WeatherSlot1;
    uint8_t WeatherSlot2;
    uint8_t WeatherSlot3;
    uint8_t LowBatteryThreshold;
    uint8_t BatteryWidth;
    uint8_t DigitWidth;
    uint8_t DotWidth;
    uint8_t DotHeight;
    uint8_t DotHorizontalGap;
    uint8_t DotVerticalGap;
    uint8_t LayoutRowCount;
    uint8_t RowWidgets[WATCH_LAYOUT_MAX_ROWS]; // WidgetId of each row, from top to bottom
    uint8_t SliderWeatherForecastPreviewHoursCount;
    uint8_t WeatherUpdateIntervalMinutes;
    char ThemeValue[10];
    uint8_t DotRings[DOT_RING_MAX_COUNT]; // DotRingContent of each ring, from the rim to the center
    uint16_t StepGoal;
    uint8_t DateFormat; // DateFormat
    uint8_t TemperatureUnit; // TemperatureUnit
    uint8_t TimeFont; // TimeFont
    uint8_t ShowSeconds; // SecondsMode
    uint8_t ThemeContrast; // 1 to 3, 1 shows the colors of the theme. Not used by the CUSTOM theme.
    uint8_t ThemeIntensity; // 1 to 5, 3 shows the colors of the theme. Not used by the CUSTOM theme.
    bool ShowYear: 1;
    bool ShowWeekdayAbbreviation: 1;
    bool WeekdayAbbreviationUppercase: 1;
    bool DateZeroPadding: 1;
    bool DotAutoScale: 1;
    bool WeatherUseSimulation: 1;
    bool WeatherUseApparentTemp: 1;
    bool ShowAmPm: 1; // only used with the 12-hour clock

    // runtime data (internal use only)
    bool InitialSyncDone: 1;
} __attribute__((__packed__)) ClaySettings;

// get current settings struct
ClaySettings *clay_get_settings();

// whether any visible row of the configured layout shows the given widget
bool clay_layout_contains(WidgetId widget);

// correct all values that are out of range, for settings from persistent storage and from the phone
ClaySettings *clay_sanitize_settings(ClaySettings *settings);

// save current settings struct to persistent storage
ClaySettings *clay_save_settings(ClaySettings *settings);

// load settings from persistent storage
ClaySettings *clay_load_settings();

// print current settings values for debugging
void clay_log_settings_debug(const char *context_label, ClaySettings *settings);

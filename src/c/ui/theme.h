#pragma once
#include <pebble.h>
#include "../settings/clay_settings.h"

// Themes
enum ThemeEnum {
    DARK,
    LIGHT,
    CUSTOM,
    PRESET, // one of the presets in theme_presets.c
};

typedef struct Theme {
    enum ThemeEnum CurrentThemeEnum;

    // General Colors
    GColor BackgroundColor;

    // Marker shown while the phone is disconnected
    GColor DisconnectedColor;

    // Time Layer
    GColor TimeTextColor;
    // Date Layer
    GColor DateTextColor;
    GColor WeekdayTextColor;
    GColor DateSeparatorColor;

    // Battery Bar Layer
    GColor BatteryOutlineColor;
    GColor BatteryFillColor;
    GColor BatteryLowColor;

    // Weather Layer
    GColor WeatherTextColor;
    GColor WeatherMaxTempColor;
    GColor WeatherCurrentTempColor;
    GColor WeatherMinTempColor;
    GColor WeatherAxisTickColor;
    GColor WeatherIndicatorColor;
    GColor WeatherSeparatorColor;

#if defined(PBL_COLOR)
    // Forecast Graph Colors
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

    // Stepcount layer
    GColor StepcountTextColor;

    // Heartrate layer
    GColor HeartrateTextColor;

    // Complication layer
    GColor ComplicationTextColor;
} __attribute__((__packed__)) Theme;

// Get current Theme struct
Theme *theme_get_theme();

// Returns the color to draw with on the background of the current theme. The same color, except on black and white
// watches with a black background: they would draw dark colors in black, so these become white.
GColor theme_visible_color(GColor color);

// Set the theme selected in the settings and the background color of the window
void apply_theme_from_settings(ClaySettings *settings, Window *window);

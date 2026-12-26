#pragma once
#include <pebble.h>
#include "../settings/clay_settings.h"

// Themes
enum ThemeEnum {
    DARK,
    LIGHT,
    CUSTOM
};

typedef struct Theme {
    enum ThemeEnum CurrentThemeEnum;

    // General Colors
    GColor BackgroundColor;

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

    // Fonts
    GFont TimeFont;
} __attribute__((__packed__)) Theme;

// Theme *theme_create_custom(Theme theme);

Theme *theme_set_fonts(Theme *theme, bool showSeconds);

// Get current Theme struct
Theme *theme_get_theme();

// Returns the color to draw with on the background of the current theme. The same color, except on black and white
// watches with a black background: they would draw dark colors in black, so these become white.
GColor theme_visible_color(GColor color);

// method to set application theme
// @param theme        one of the ThemeEnum values DARK, LIGHT
//                     if you want to set a custom theme use init_custom_theme();
// @param showSeconds  specifies if the time shows seconds (to properly select font size)
void set_theme(enum ThemeEnum theme, bool showSeconds);

// method to initialize custom theme with custom colors
// @param theme        the custom theme
void set_custom_theme(Theme *theme);

void apply_theme_from_settings(ClaySettings *settings, Window *window);

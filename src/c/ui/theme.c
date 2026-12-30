#include <pebble.h>
#include "theme.h"
#include "theme_presets.h"
#include "color_adjustment.h"
#include <string.h>

static Theme s_theme;

GColor theme_visible_color(const GColor color) {
#if defined(PBL_COLOR)
    return color;
#else
    // Black and white watches draw dark colors like red as black, which can't be seen on a black background
    const GColor background = s_theme.BackgroundColor;
    const int luminance = (2126 * color.r + 7152 * color.g + 722 * color.b) / 3;
    const bool is_drawn_black = luminance <= 3333;
    const bool is_background_black = gcolor_equal(background, GColorBlack);
    return is_drawn_black && is_background_black && !gcolor_equal(color, background) ? GColorWhite : color;
#endif
}

static void ensure_colors_are_visible(Theme *theme) {
    GColor *colors[] = {
        &theme->TimeTextColor, &theme->DateTextColor, &theme->WeekdayTextColor, &theme->DateSeparatorColor,
        &theme->BatteryOutlineColor, &theme->BatteryFillColor, &theme->BatteryLowColor,
        &theme->WeatherTextColor, &theme->WeatherMaxTempColor, &theme->WeatherCurrentTempColor,
        &theme->WeatherMinTempColor, &theme->WeatherAxisTickColor, &theme->WeatherIndicatorColor,
        &theme->WeatherSeparatorColor, &theme->StepcountTextColor, &theme->HeartrateTextColor,
        &theme->ComplicationTextColor, &theme->DisconnectedColor,
    };
    for (size_t i = 0; i < ARRAY_LENGTH(colors); i++) {
        *colors[i] = theme_visible_color(*colors[i]);
    }
}

static void set_colors(Theme *theme, enum ThemeEnum themeEnum) {
    GColor mainTextColor;
    GColor foregroundColor;

    switch (themeEnum) {
        case LIGHT:
            mainTextColor = GColorBlack;
            foregroundColor = GColorBlack;

            theme->BackgroundColor = GColorWhite;
            break;
        case DARK:
        default:
            mainTextColor = GColorWhite;
            foregroundColor = GColorWhite;

            theme->BackgroundColor = GColorBlack;
            break;
    }

    theme->DisconnectedColor = GColorRed;

    theme->TimeTextColor = mainTextColor;
    theme->DateTextColor = mainTextColor;
    theme->WeekdayTextColor = mainTextColor;
    theme->DateSeparatorColor = mainTextColor;

    theme->BatteryOutlineColor = foregroundColor;
    theme->BatteryFillColor = foregroundColor;
    theme->BatteryLowColor = GColorRed;

    theme->WeatherTextColor = mainTextColor;
    theme->WeatherMaxTempColor = GColorRed;
    theme->WeatherCurrentTempColor = mainTextColor;
    theme->WeatherMinTempColor = GColorPictonBlue;
    theme->WeatherAxisTickColor = GColorDarkGray;
    theme->WeatherIndicatorColor = mainTextColor;
    theme->WeatherSeparatorColor = GColorLightGray;

#if defined(PBL_COLOR)
    // Forecast Graph Colors
    theme->ForecastTempColorM10 = GColorBlueMoon;
    theme->ForecastTempColor0 = GColorPictonBlue;
    theme->ForecastTempColor10 = GColorGreen;
    theme->ForecastTempColor20 = GColorChromeYellow;
    theme->ForecastTempColor30 = GColorOrange;
    theme->ForecastTempColor40 = GColorRed;

    theme->ForecastRainColor0 = GColorLightGray;
    theme->ForecastRainColor3 = GColorPictonBlue;
    theme->ForecastRainColor10 = GColorBlueMoon;
    theme->ForecastRainColor50 = GColorBlue;
    theme->ForecastRainColor100 = GColorDukeBlue;
#endif

    theme->StepcountTextColor = mainTextColor;
    theme->HeartrateTextColor = mainTextColor;
    theme->ComplicationTextColor = mainTextColor;
}

Theme *theme_get_theme() {
    return &s_theme;
}

static void set_theme(enum ThemeEnum themeEnum) {
    s_theme.CurrentThemeEnum = themeEnum;

    set_colors(&s_theme, themeEnum);
}

static void set_preset_theme(const ThemePreset *preset) {
#if defined(PBL_COLOR)
    s_theme = preset->colors;
#else
    set_theme(preset->monochrome_theme);
#endif
}

static void set_custom_theme(const Theme *theme) {
    s_theme = *theme;
}

void apply_theme_from_settings(ClaySettings *settings, Window *window) {
    APP_LOG(APP_LOG_LEVEL_DEBUG, "apply_theme_from_settings");
    enum ThemeEnum theme;
    const ThemePreset *preset = theme_preset_find(settings->ThemeValue);
    if (settings->ThemeValue[0] == '\0') {
        strcpy(settings->ThemeValue, THEME_LIGHT_STR);
    }
    if (strcmp(settings->ThemeValue, THEME_LIGHT_STR) == 0) {
        theme = LIGHT;
    } else if (strcmp(settings->ThemeValue, THEME_DARK_STR) == 0) {
        theme = DARK;
    } else if (preset) {
        theme = PRESET;
    } else {
        theme = CUSTOM;
    }

    if (theme == CUSTOM) {
        Theme custom_theme;
        custom_theme.CurrentThemeEnum = CUSTOM;
        custom_theme.BackgroundColor = settings->BackgroundColor;
        custom_theme.DisconnectedColor = GColorRed;
        custom_theme.TimeTextColor = settings->TimeTextColor;
        custom_theme.DateTextColor = settings->DateTextColor;
        custom_theme.WeekdayTextColor = settings->WeekdayTextColor;
        custom_theme.DateSeparatorColor = settings->DateSeparatorColor;
        custom_theme.BatteryOutlineColor = settings->BatteryFrameColor;
        custom_theme.BatteryFillColor = settings->BatteryFillColor;
        custom_theme.BatteryLowColor = settings->BatteryLowColor;
        custom_theme.WeatherTextColor = settings->WeatherTextColor;
        custom_theme.WeatherMaxTempColor = settings->WeatherMaxTempColor;
        custom_theme.WeatherCurrentTempColor = settings->WeatherCurrentTempColor;
        custom_theme.WeatherMinTempColor = settings->WeatherMinTempColor;
        custom_theme.WeatherAxisTickColor = settings->WeatherAxisTickColor;
        custom_theme.WeatherIndicatorColor = settings->WeatherIndicatorColor;
        custom_theme.WeatherSeparatorColor = settings->WeatherSeparatorColor;

#if defined(PBL_COLOR)
        custom_theme.ForecastTempColorM10 = settings->ForecastTempColorM10;
        custom_theme.ForecastTempColor0 = settings->ForecastTempColor0;
        custom_theme.ForecastTempColor10 = settings->ForecastTempColor10;
        custom_theme.ForecastTempColor20 = settings->ForecastTempColor20;
        custom_theme.ForecastTempColor30 = settings->ForecastTempColor30;
        custom_theme.ForecastTempColor40 = settings->ForecastTempColor40;

        custom_theme.ForecastRainColor0 = settings->ForecastRainColor0;
        custom_theme.ForecastRainColor3 = settings->ForecastRainColor3;
        custom_theme.ForecastRainColor10 = settings->ForecastRainColor10;
        custom_theme.ForecastRainColor50 = settings->ForecastRainColor50;
        custom_theme.ForecastRainColor100 = settings->ForecastRainColor100;
#endif

        custom_theme.StepcountTextColor = settings->StepcountTextColor;
        custom_theme.HeartrateTextColor = settings->HeartrateTextColor;
        custom_theme.ComplicationTextColor = settings->ComplicationTextColor;

        set_custom_theme(&custom_theme);
    } else if (theme == PRESET) {
        set_preset_theme(preset);
    } else {
        set_theme(theme);
    }

#if defined(PBL_COLOR)
    // The custom colors are shown as they were picked
    if (theme != CUSTOM) {
        // All fields after the background are colors
        const size_t color_count = (sizeof(Theme) - offsetof(Theme, BackgroundColor)) / sizeof(GColor) - 1;
        color_adjust(
            &s_theme.BackgroundColor, &s_theme.BackgroundColor + 1, color_count,
            settings->ThemeIntensity, settings->ThemeContrast
        );
    }
#endif

    ensure_colors_are_visible(&s_theme);

    // Safely update the window background if the window exists
    if (window) {
        window_set_background_color(window, theme_get_theme()->BackgroundColor);
    }
}

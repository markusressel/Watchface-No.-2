#include <pebble.h>
#include "theme_presets.h"

#include <string.h>

// Black and white watches show the LIGHT or DARK theme instead, so they don't need the colors
#if defined(PBL_COLOR)
#define PRESET_COLORS(...) .colors = {.CurrentThemeEnum = PRESET, __VA_ARGS__},
#else
#define PRESET_COLORS(...)
#endif

// Rules for the colors:
// - The contrast to the background is at least 4.5:1 for text and dots, and 3:1 for the graph (WCAG). theme_test.c
//   checks it.
// - Colors that mean different things also differ for color-blind people: the maximum, current and minimum temperature,
//   a low and a normal battery, the temperature and the rain in the graph.
static const ThemePreset PRESETS[] = {
    // Ocean: blues and cyans, with coral for warnings and heat
    {
        .value = "OCEAN_L",
        .monochrome_theme = LIGHT,
        PRESET_COLORS(
            .BackgroundColor = GColorCeleste,
            .TimeTextColor = GColorOxfordBlue, .DateTextColor = GColorOxfordBlue,
            .WeekdayTextColor = GColorCobaltBlue, .DateSeparatorColor = GColorMidnightGreen,
            .BatteryOutlineColor = GColorOxfordBlue, .BatteryFillColor = GColorCobaltBlue,
            .BatteryLowColor = GColorDarkCandyAppleRed, .DisconnectedColor = GColorDarkCandyAppleRed,
            .WeatherTextColor = GColorOxfordBlue, .WeatherCurrentTempColor = GColorOxfordBlue,
            .WeatherMaxTempColor = GColorDarkCandyAppleRed, .WeatherMinTempColor = GColorBlue,
            .WeatherAxisTickColor = GColorLiberty, .WeatherIndicatorColor = GColorOxfordBlue,
            .WeatherSeparatorColor = GColorCobaltBlue,
            .ForecastTempColorM10 = GColorOxfordBlue, .ForecastTempColor0 = GColorMidnightGreen,
            .ForecastTempColor10 = GColorDarkGreen, .ForecastTempColor20 = GColorArmyGreen,
            .ForecastTempColor30 = GColorWindsorTan, .ForecastTempColor40 = GColorDarkCandyAppleRed,
            .ForecastRainColor0 = GColorLiberty, .ForecastRainColor3 = GColorVeryLightBlue,
            .ForecastRainColor10 = GColorVeryLightBlue, .ForecastRainColor50 = GColorBlueMoon,
            .ForecastRainColor100 = GColorBlue,
            .StepcountTextColor = GColorMidnightGreen, .HeartrateTextColor = GColorJazzberryJam,
            .ComplicationTextColor = GColorDukeBlue
        )
    },
    {
        .value = "OCEAN_D",
        .monochrome_theme = DARK,
        PRESET_COLORS(
            .BackgroundColor = GColorOxfordBlue,
            .TimeTextColor = GColorWhite, .DateTextColor = GColorCeleste,
            .WeekdayTextColor = GColorCyan, .DateSeparatorColor = GColorPictonBlue,
            .BatteryOutlineColor = GColorCeleste, .BatteryFillColor = GColorCyan,
            .BatteryLowColor = GColorSunsetOrange, .DisconnectedColor = GColorSunsetOrange,
            .WeatherTextColor = GColorWhite, .WeatherCurrentTempColor = GColorWhite,
            .WeatherMaxTempColor = GColorRajah, .WeatherMinTempColor = GColorPictonBlue,
            .WeatherAxisTickColor = GColorCadetBlue, .WeatherIndicatorColor = GColorWhite,
            .WeatherSeparatorColor = GColorCadetBlue,
            .ForecastTempColorM10 = GColorWhite, .ForecastTempColor0 = GColorCeleste,
            .ForecastTempColor10 = GColorElectricBlue, .ForecastTempColor20 = GColorPastelYellow,
            .ForecastTempColor30 = GColorRajah, .ForecastTempColor40 = GColorSunsetOrange,
            .ForecastRainColor0 = GColorCadetBlue, .ForecastRainColor3 = GColorTiffanyBlue,
            .ForecastRainColor10 = GColorVividCerulean, .ForecastRainColor50 = GColorVeryLightBlue,
            .ForecastRainColor100 = GColorBlueMoon,
            .StepcountTextColor = GColorMediumAquamarine, .HeartrateTextColor = GColorMelon,
            .ComplicationTextColor = GColorBabyBlueEyes
        )
    },
    // Ember: glowing coals at night, dark red ink on cream paper at day, with violet as the cold color
    {
        .value = "EMBER_L",
        .monochrome_theme = LIGHT,
        PRESET_COLORS(
            .BackgroundColor = GColorPastelYellow,
            .TimeTextColor = GColorBulgarianRose, .DateTextColor = GColorBulgarianRose,
            .WeekdayTextColor = GColorDarkCandyAppleRed, .DateSeparatorColor = GColorWindsorTan,
            .BatteryOutlineColor = GColorBulgarianRose, .BatteryFillColor = GColorImperialPurple,
            .BatteryLowColor = GColorDarkCandyAppleRed, .DisconnectedColor = GColorDarkCandyAppleRed,
            .WeatherTextColor = GColorBulgarianRose, .WeatherCurrentTempColor = GColorBulgarianRose,
            .WeatherMaxTempColor = GColorWindsorTan, .WeatherMinTempColor = GColorIndigo,
            .WeatherAxisTickColor = GColorWindsorTan, .WeatherIndicatorColor = GColorBulgarianRose,
            .WeatherSeparatorColor = GColorWindsorTan,
            .ForecastTempColorM10 = GColorOxfordBlue, .ForecastTempColor0 = GColorImperialPurple,
            .ForecastTempColor10 = GColorArmyGreen, .ForecastTempColor20 = GColorWindsorTan,
            .ForecastTempColor30 = GColorDarkCandyAppleRed, .ForecastTempColor40 = GColorRed,
            .ForecastRainColor0 = GColorPurpureus, .ForecastRainColor3 = GColorLavenderIndigo,
            .ForecastRainColor10 = GColorVividViolet, .ForecastRainColor50 = GColorElectricUltramarine,
            .ForecastRainColor100 = GColorBlue,
            .StepcountTextColor = GColorWindsorTan, .HeartrateTextColor = GColorJazzberryJam,
            .ComplicationTextColor = GColorImperialPurple
        )
    },
    {
        .value = "EMBER_D",
        .monochrome_theme = DARK,
        PRESET_COLORS(
            .BackgroundColor = GColorBlack,
            .TimeTextColor = GColorPastelYellow, .DateTextColor = GColorChromeYellow,
            .WeekdayTextColor = GColorOrange, .DateSeparatorColor = GColorOrange,
            .BatteryOutlineColor = GColorRajah, .BatteryFillColor = GColorChromeYellow,
            .BatteryLowColor = GColorRed, .DisconnectedColor = GColorRed,
            .WeatherTextColor = GColorPastelYellow, .WeatherCurrentTempColor = GColorPastelYellow,
            .WeatherMaxTempColor = GColorOrange, .WeatherMinTempColor = GColorLavenderIndigo,
            .WeatherAxisTickColor = GColorWindsorTan, .WeatherIndicatorColor = GColorPastelYellow,
            .WeatherSeparatorColor = GColorOrange,
            .ForecastTempColorM10 = GColorBabyBlueEyes, .ForecastTempColor0 = GColorRichBrilliantLavender,
            .ForecastTempColor10 = GColorPastelYellow, .ForecastTempColor20 = GColorYellow,
            .ForecastTempColor30 = GColorChromeYellow, .ForecastTempColor40 = GColorOrange,
            .ForecastRainColor0 = GColorPurpureus, .ForecastRainColor3 = GColorLavenderIndigo,
            .ForecastRainColor10 = GColorVividViolet, .ForecastRainColor50 = GColorVeryLightBlue,
            .ForecastRainColor100 = GColorBlueMoon,
            .StepcountTextColor = GColorChromeYellow, .HeartrateTextColor = GColorSunsetOrange,
            .ComplicationTextColor = GColorRajah
        )
    },
    // Terminal: the green phosphor of an old monitor, and the green LCD of an old handheld
    {
        .value = "TERM_L",
        .monochrome_theme = LIGHT,
        PRESET_COLORS(
            .BackgroundColor = GColorMintGreen,
            .TimeTextColor = GColorBlack, .DateTextColor = GColorBlack,
            .WeekdayTextColor = GColorDarkGreen, .DateSeparatorColor = GColorDarkGreen,
            .BatteryOutlineColor = GColorBlack, .BatteryFillColor = GColorBlack,
            .BatteryLowColor = GColorDarkCandyAppleRed, .DisconnectedColor = GColorDarkCandyAppleRed,
            .WeatherTextColor = GColorBlack, .WeatherCurrentTempColor = GColorBlack,
            .WeatherMaxTempColor = GColorDarkCandyAppleRed, .WeatherMinTempColor = GColorDukeBlue,
            .WeatherAxisTickColor = GColorArmyGreen, .WeatherIndicatorColor = GColorBlack,
            .WeatherSeparatorColor = GColorDarkGreen,
            .ForecastTempColorM10 = GColorOxfordBlue, .ForecastTempColor0 = GColorMidnightGreen,
            .ForecastTempColor10 = GColorDarkGreen, .ForecastTempColor20 = GColorArmyGreen,
            .ForecastTempColor30 = GColorWindsorTan, .ForecastTempColor40 = GColorDarkCandyAppleRed,
            .ForecastRainColor0 = GColorLiberty, .ForecastRainColor3 = GColorVeryLightBlue,
            .ForecastRainColor10 = GColorVeryLightBlue, .ForecastRainColor50 = GColorBlueMoon,
            .ForecastRainColor100 = GColorBlue,
            .StepcountTextColor = GColorDarkGreen, .HeartrateTextColor = GColorDarkCandyAppleRed,
            .ComplicationTextColor = GColorMidnightGreen
        )
    },
    {
        .value = "TERM_D",
        .monochrome_theme = DARK,
        PRESET_COLORS(
            .BackgroundColor = GColorBlack,
            .TimeTextColor = GColorGreen, .DateTextColor = GColorGreen,
            .WeekdayTextColor = GColorMintGreen, .DateSeparatorColor = GColorIslamicGreen,
            .BatteryOutlineColor = GColorIslamicGreen, .BatteryFillColor = GColorGreen,
            .BatteryLowColor = GColorRed, .DisconnectedColor = GColorRed,
            .WeatherTextColor = GColorGreen, .WeatherCurrentTempColor = GColorMintGreen,
            .WeatherMaxTempColor = GColorChromeYellow, .WeatherMinTempColor = GColorVividCerulean,
            .WeatherAxisTickColor = GColorIslamicGreen, .WeatherIndicatorColor = GColorMintGreen,
            .WeatherSeparatorColor = GColorIslamicGreen,
            .ForecastTempColorM10 = GColorElectricBlue, .ForecastTempColor0 = GColorMediumSpringGreen,
            .ForecastTempColor10 = GColorGreen, .ForecastTempColor20 = GColorSpringBud,
            .ForecastTempColor30 = GColorYellow, .ForecastTempColor40 = GColorChromeYellow,
            .ForecastRainColor0 = GColorMayGreen, .ForecastRainColor3 = GColorJaegerGreen,
            .ForecastRainColor10 = GColorTiffanyBlue, .ForecastRainColor50 = GColorVividCerulean,
            .ForecastRainColor100 = GColorBlueMoon,
            .StepcountTextColor = GColorScreaminGreen, .HeartrateTextColor = GColorIcterine,
            .ComplicationTextColor = GColorMediumSpringGreen
        )
    },
    // Neon: magenta and cyan on purple, and purple ink on white
    {
        .value = "NEON_L",
        .monochrome_theme = LIGHT,
        PRESET_COLORS(
            .BackgroundColor = GColorWhite,
            .TimeTextColor = GColorIndigo, .DateTextColor = GColorImperialPurple,
            .WeekdayTextColor = GColorPurple, .DateSeparatorColor = GColorPurple,
            .BatteryOutlineColor = GColorIndigo, .BatteryFillColor = GColorMidnightGreen,
            .BatteryLowColor = GColorDarkCandyAppleRed, .DisconnectedColor = GColorDarkCandyAppleRed,
            .WeatherTextColor = GColorImperialPurple, .WeatherCurrentTempColor = GColorOxfordBlue,
            .WeatherMaxTempColor = GColorJazzberryJam, .WeatherMinTempColor = GColorVeryLightBlue,
            .WeatherAxisTickColor = GColorPurpureus, .WeatherIndicatorColor = GColorIndigo,
            .WeatherSeparatorColor = GColorPurple,
            .ForecastTempColorM10 = GColorOxfordBlue, .ForecastTempColor0 = GColorMidnightGreen,
            .ForecastTempColor10 = GColorMidnightGreen, .ForecastTempColor20 = GColorImperialPurple,
            .ForecastTempColor30 = GColorJazzberryJam, .ForecastTempColor40 = GColorFolly,
            .ForecastRainColor0 = GColorPurpureus, .ForecastRainColor3 = GColorLavenderIndigo,
            .ForecastRainColor10 = GColorVividViolet, .ForecastRainColor50 = GColorVividViolet,
            .ForecastRainColor100 = GColorPurple,
            .StepcountTextColor = GColorMidnightGreen, .HeartrateTextColor = GColorJazzberryJam,
            .ComplicationTextColor = GColorIndigo
        )
    },
    {
        .value = "NEON_D",
        .monochrome_theme = DARK,
        PRESET_COLORS(
            .BackgroundColor = GColorImperialPurple,
            .TimeTextColor = GColorCyan, .DateTextColor = GColorRichBrilliantLavender,
            .WeekdayTextColor = GColorShockingPink, .DateSeparatorColor = GColorShockingPink,
            .BatteryOutlineColor = GColorRichBrilliantLavender, .BatteryFillColor = GColorCyan,
            .BatteryLowColor = GColorChromeYellow, .DisconnectedColor = GColorChromeYellow,
            .WeatherTextColor = GColorWhite, .WeatherCurrentTempColor = GColorWhite,
            .WeatherMaxTempColor = GColorChromeYellow, .WeatherMinTempColor = GColorPictonBlue,
            .WeatherAxisTickColor = GColorLavenderIndigo, .WeatherIndicatorColor = GColorWhite,
            .WeatherSeparatorColor = GColorShockingPink,
            .ForecastTempColorM10 = GColorElectricBlue, .ForecastTempColor0 = GColorCeleste,
            .ForecastTempColor10 = GColorWhite, .ForecastTempColor20 = GColorPastelYellow,
            .ForecastTempColor30 = GColorYellow, .ForecastTempColor40 = GColorChromeYellow,
            .ForecastRainColor0 = GColorPurpureus, .ForecastRainColor3 = GColorLavenderIndigo,
            .ForecastRainColor10 = GColorLavenderIndigo, .ForecastRainColor50 = GColorShockingPink,
            .ForecastRainColor100 = GColorMagenta,
            .StepcountTextColor = GColorCyan, .HeartrateTextColor = GColorMelon,
            .ComplicationTextColor = GColorIcterine
        )
    },
    // Prism: neutral text, and an own color for each widget, so that they are easy to tell apart
    {
        .value = "PRISM_L",
        .monochrome_theme = LIGHT,
        PRESET_COLORS(
            .BackgroundColor = GColorWhite,
            .TimeTextColor = GColorBlack, .DateTextColor = GColorBlack,
            .WeekdayTextColor = GColorWindsorTan, .DateSeparatorColor = GColorDarkGray,
            .BatteryOutlineColor = GColorBlack, .BatteryFillColor = GColorMidnightGreen,
            .BatteryLowColor = GColorDarkCandyAppleRed, .DisconnectedColor = GColorDarkCandyAppleRed,
            .WeatherTextColor = GColorBlack, .WeatherCurrentTempColor = GColorBlack,
            .WeatherMaxTempColor = GColorDarkCandyAppleRed, .WeatherMinTempColor = GColorCobaltBlue,
            .WeatherAxisTickColor = GColorDarkGray, .WeatherIndicatorColor = GColorBlack,
            .WeatherSeparatorColor = GColorDarkGray,
            .ForecastTempColorM10 = GColorOxfordBlue, .ForecastTempColor0 = GColorMidnightGreen,
            .ForecastTempColor10 = GColorDarkGreen, .ForecastTempColor20 = GColorArmyGreen,
            .ForecastTempColor30 = GColorWindsorTan, .ForecastTempColor40 = GColorDarkCandyAppleRed,
            .ForecastRainColor0 = GColorLiberty, .ForecastRainColor3 = GColorVeryLightBlue,
            .ForecastRainColor10 = GColorVeryLightBlue, .ForecastRainColor50 = GColorBlueMoon,
            .ForecastRainColor100 = GColorBlue,
            .StepcountTextColor = GColorMidnightGreen, .HeartrateTextColor = GColorPurple,
            .ComplicationTextColor = GColorIndigo
        )
    },
    {
        .value = "PRISM_D",
        .monochrome_theme = DARK,
        PRESET_COLORS(
            .BackgroundColor = GColorBlack,
            .TimeTextColor = GColorWhite, .DateTextColor = GColorWhite,
            .WeekdayTextColor = GColorChromeYellow, .DateSeparatorColor = GColorLightGray,
            .BatteryOutlineColor = GColorLightGray, .BatteryFillColor = GColorMediumSpringGreen,
            .BatteryLowColor = GColorSunsetOrange, .DisconnectedColor = GColorSunsetOrange,
            .WeatherTextColor = GColorWhite, .WeatherCurrentTempColor = GColorWhite,
            .WeatherMaxTempColor = GColorOrange, .WeatherMinTempColor = GColorPictonBlue,
            .WeatherAxisTickColor = GColorLightGray, .WeatherIndicatorColor = GColorWhite,
            .WeatherSeparatorColor = GColorLightGray,
            .ForecastTempColorM10 = GColorBabyBlueEyes, .ForecastTempColor0 = GColorElectricBlue,
            .ForecastTempColor10 = GColorMediumSpringGreen, .ForecastTempColor20 = GColorIcterine,
            .ForecastTempColor30 = GColorChromeYellow, .ForecastTempColor40 = GColorOrange,
            .ForecastRainColor0 = GColorLiberty, .ForecastRainColor3 = GColorVeryLightBlue,
            .ForecastRainColor10 = GColorBlueMoon, .ForecastRainColor50 = GColorVeryLightBlue,
            .ForecastRainColor100 = GColorLavenderIndigo,
            .StepcountTextColor = GColorMediumSpringGreen, .HeartrateTextColor = GColorRichBrilliantLavender,
            .ComplicationTextColor = GColorIcterine
        )
    },
};

const ThemePreset *theme_preset_find(const char *value) {
    for (size_t i = 0; i < ARRAY_LENGTH(PRESETS); i++) {
        if (strcmp(PRESETS[i].value, value) == 0) {
            return &PRESETS[i];
        }
    }
    return NULL;
}

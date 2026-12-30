#include "unity/unity.h"

#include <stdio.h>   // For printf (still useful for general output)
#include <stdbool.h> // For bool
#include <string.h>  // For strcmp
#include <pebble.h>  // Include pebble.h for GColor, GFont, etc.

#include "../../src/c/ui/theme.h"
#include "../../src/c/ui/theme.c" // Include the C implementation file directly for testing
#include "../../src/c/ui/theme_presets.c"
#include "../../src/c/ui/color_adjustment.c"

// Unity setup and teardown functions (required even if empty)
void setUp(void) {
}

void tearDown(void) {
}

// Test function for set_theme with DARK theme
void test_set_theme_dark(void) {
    set_theme(DARK);
    Theme *theme = theme_get_theme();

    TEST_ASSERT_EQUAL(DARK, theme->CurrentThemeEnum);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->BackgroundColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->TimeTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->DateTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->WeekdayTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->DateSeparatorColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->BatteryOutlineColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->BatteryFillColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorRed.argb, theme->BatteryLowColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->WeatherTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorDarkGray.argb, theme->WeatherAxisTickColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->WeatherIndicatorColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorLightGray.argb, theme->WeatherSeparatorColor.argb);

#if defined(PBL_COLOR)
    TEST_ASSERT_EQUAL_HEX(GColorBlueMoon.argb, theme->ForecastTempColorM10.argb);
    TEST_ASSERT_EQUAL_HEX(GColorPictonBlue.argb, theme->ForecastTempColor0.argb);
    TEST_ASSERT_EQUAL_HEX(GColorGreen.argb, theme->ForecastTempColor10.argb);
    TEST_ASSERT_EQUAL_HEX(GColorChromeYellow.argb, theme->ForecastTempColor20.argb);
    TEST_ASSERT_EQUAL_HEX(GColorOrange.argb, theme->ForecastTempColor30.argb);
    TEST_ASSERT_EQUAL_HEX(GColorRed.argb, theme->ForecastTempColor40.argb);

    TEST_ASSERT_EQUAL_HEX(GColorLightGray.argb, theme->ForecastRainColor0.argb);
    TEST_ASSERT_EQUAL_HEX(GColorPictonBlue.argb, theme->ForecastRainColor3.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlueMoon.argb, theme->ForecastRainColor10.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlue.argb, theme->ForecastRainColor50.argb);
    TEST_ASSERT_EQUAL_HEX(GColorDukeBlue.argb, theme->ForecastRainColor100.argb);
#endif

    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->StepcountTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->HeartrateTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->ComplicationTextColor.argb);
}

// Test function for set_theme with LIGHT theme
void test_set_theme_light(void) {
    set_theme(LIGHT);
    Theme *theme = theme_get_theme();

    TEST_ASSERT_EQUAL(LIGHT, theme->CurrentThemeEnum);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->BackgroundColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->TimeTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->DateTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->WeekdayTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->DateSeparatorColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->BatteryOutlineColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->BatteryFillColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorRed.argb, theme->BatteryLowColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->WeatherTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorDarkGray.argb, theme->WeatherAxisTickColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->WeatherIndicatorColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorLightGray.argb, theme->WeatherSeparatorColor.argb);

#if defined(PBL_COLOR)
    TEST_ASSERT_EQUAL_HEX(GColorBlueMoon.argb, theme->ForecastTempColorM10.argb);
    TEST_ASSERT_EQUAL_HEX(GColorPictonBlue.argb, theme->ForecastTempColor0.argb);
    TEST_ASSERT_EQUAL_HEX(GColorGreen.argb, theme->ForecastTempColor10.argb);
    TEST_ASSERT_EQUAL_HEX(GColorChromeYellow.argb, theme->ForecastTempColor20.argb);
    TEST_ASSERT_EQUAL_HEX(GColorOrange.argb, theme->ForecastTempColor30.argb);
    TEST_ASSERT_EQUAL_HEX(GColorRed.argb, theme->ForecastTempColor40.argb);

    TEST_ASSERT_EQUAL_HEX(GColorLightGray.argb, theme->ForecastRainColor0.argb);
    TEST_ASSERT_EQUAL_HEX(GColorPictonBlue.argb, theme->ForecastRainColor3.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlueMoon.argb, theme->ForecastRainColor10.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlue.argb, theme->ForecastRainColor50.argb);
    TEST_ASSERT_EQUAL_HEX(GColorDukeBlue.argb, theme->ForecastRainColor100.argb);
#endif

    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->StepcountTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->HeartrateTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->ComplicationTextColor.argb);
}

// Test function for init_custom_theme
void test_init_custom_theme(void) {
    Theme custom_theme;
    custom_theme.CurrentThemeEnum = CUSTOM;
    custom_theme.BackgroundColor = GColorRed;
    custom_theme.TimeTextColor = GColorGreen;
    custom_theme.DateTextColor = GColorBlue;
    custom_theme.WeekdayTextColor = GColorOrange;
    custom_theme.DateSeparatorColor = GColorMagenta;
    custom_theme.BatteryOutlineColor = GColorYellow;
    custom_theme.BatteryFillColor = GColorCyan;
    custom_theme.BatteryLowColor = GColorVividCerulean;
    custom_theme.WeatherTextColor = GColorMagenta;
    custom_theme.WeatherAxisTickColor = GColorDarkGray;
    custom_theme.WeatherIndicatorColor = GColorWhite;
    custom_theme.WeatherSeparatorColor = GColorLightGray;

#if defined(PBL_COLOR)
    custom_theme.ForecastTempColorM10 = GColorBlueMoon;
    custom_theme.ForecastTempColor0 = GColorPictonBlue;
    custom_theme.ForecastTempColor10 = GColorGreen;
    custom_theme.ForecastTempColor20 = GColorChromeYellow;
    custom_theme.ForecastTempColor30 = GColorOrange;
    custom_theme.ForecastTempColor40 = GColorRed;

    custom_theme.ForecastRainColor0 = GColorLightGray;
    custom_theme.ForecastRainColor3 = GColorPictonBlue;
    custom_theme.ForecastRainColor10 = GColorBlueMoon;
    custom_theme.ForecastRainColor50 = GColorBlue;
    custom_theme.ForecastRainColor100 = GColorDukeBlue;
#endif

    custom_theme.StepcountTextColor = GColorOrange;
    custom_theme.HeartrateTextColor = GColorPurple;
    custom_theme.ComplicationTextColor = GColorCyan;

    set_custom_theme(&custom_theme);
    Theme *theme = theme_get_theme();

    TEST_ASSERT_EQUAL(CUSTOM, theme->CurrentThemeEnum);
    TEST_ASSERT_EQUAL_HEX(GColorRed.argb, theme->BackgroundColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorGreen.argb, theme->TimeTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlue.argb, theme->DateTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorOrange.argb, theme->WeekdayTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorMagenta.argb, theme->DateSeparatorColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorYellow.argb, theme->BatteryOutlineColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorCyan.argb, theme->BatteryFillColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorMagenta.argb, theme->WeatherTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorLightGray.argb, theme->WeatherSeparatorColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorOrange.argb, theme->StepcountTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorPurple.argb, theme->HeartrateTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorCyan.argb, theme->ComplicationTextColor.argb);
}

void test_apply_theme_from_settings_light(void) {
    ClaySettings settings;
    memset(&settings, 0, sizeof(ClaySettings));
    strcpy(settings.ThemeValue, THEME_LIGHT_STR);
    settings.ShowSeconds = false;

    apply_theme_from_settings(&settings, NULL);
    Theme *theme = theme_get_theme();

    TEST_ASSERT_EQUAL(LIGHT, theme->CurrentThemeEnum);
    TEST_ASSERT_EQUAL_HEX(GColorWhite.argb, theme->BackgroundColor.argb);
}

// Test apply_theme_from_settings with DARK theme
void test_apply_theme_from_settings_dark(void) {
    ClaySettings settings;
    memset(&settings, 0, sizeof(ClaySettings));
    strcpy(settings.ThemeValue, THEME_DARK_STR);
    settings.ShowSeconds = true;

    apply_theme_from_settings(&settings, NULL);
    Theme *theme = theme_get_theme();

    TEST_ASSERT_EQUAL(DARK, theme->CurrentThemeEnum);
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme->BackgroundColor.argb);
}

// Test apply_theme_from_settings with CUSTOM theme
void test_apply_theme_from_settings_custom(void) {
    ClaySettings settings;
    memset(&settings, 0, sizeof(ClaySettings));
    strcpy(settings.ThemeValue, THEME_CUSTOM_STR);
    settings.BackgroundColor = GColorRed;
    settings.TimeTextColor = GColorGreen;
    settings.WeekdayTextColor = GColorBlue;
    settings.DateSeparatorColor = GColorOrange;
    settings.WeatherSeparatorColor = GColorLightGray;
    settings.ShowSeconds = false;

    apply_theme_from_settings(&settings, NULL);
    Theme *theme = theme_get_theme();

    TEST_ASSERT_EQUAL(CUSTOM, theme->CurrentThemeEnum);
    TEST_ASSERT_EQUAL_HEX(GColorRed.argb, theme->BackgroundColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorGreen.argb, theme->TimeTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorBlue.argb, theme->WeekdayTextColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorOrange.argb, theme->DateSeparatorColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorLightGray.argb, theme->WeatherSeparatorColor.argb);
}

// Test apply_theme_from_settings with default (empty) theme value
void test_apply_theme_from_settings_default(void) {
    ClaySettings settings;
    memset(&settings, 0, sizeof(ClaySettings));
    settings.ThemeValue[0] = '\0';

    apply_theme_from_settings(&settings, NULL);
    Theme *theme = theme_get_theme();

    // Should fallback to LIGHT according to theme.c logic
    TEST_ASSERT_EQUAL(LIGHT, theme->CurrentThemeEnum);
    TEST_ASSERT_EQUAL_STRING(THEME_LIGHT_STR, settings.ThemeValue);
}


// The luminance decides how black and white watches draw a color. Red and dark gray would be black.
void test_dark_colors_are_visible_on_black_and_white_watches(void) {
    ClaySettings settings;
    memset(&settings, 0, sizeof(ClaySettings));
    strcpy(settings.ThemeValue, THEME_DARK_STR);
    apply_theme_from_settings(&settings, NULL);
    const Theme *theme = theme_get_theme();

#if defined(PBL_COLOR)
    const GColor red = GColorRed;
    const GColor dark_gray = GColorDarkGray;
#else
    const GColor red = GColorWhite;
    const GColor dark_gray = GColorWhite;
#endif
    TEST_ASSERT_EQUAL_HEX(red.argb, theme->BatteryLowColor.argb);
    TEST_ASSERT_EQUAL_HEX(red.argb, theme->WeatherMaxTempColor.argb);
    TEST_ASSERT_EQUAL_HEX(red.argb, theme_visible_color(GColorRed).argb);
    TEST_ASSERT_EQUAL_HEX(dark_gray.argb, theme->WeatherAxisTickColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorLightGray.argb, theme->WeatherSeparatorColor.argb);
    // The color of the background hides something on purpose
    TEST_ASSERT_EQUAL_HEX(GColorBlack.argb, theme_visible_color(GColorBlack).argb);

    strcpy(settings.ThemeValue, THEME_LIGHT_STR);
    apply_theme_from_settings(&settings, NULL);
    TEST_ASSERT_EQUAL_HEX(GColorRed.argb, theme->BatteryLowColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorRed.argb, theme_visible_color(GColorRed).argb);
}

static void apply_theme_value(ClaySettings *settings, const char *value) {
    strcpy(settings->ThemeValue, value);
    apply_theme_from_settings(settings, NULL);
}

// The marker for the missing phone was always red, in all themes that existed before the presets
void test_disconnected_color(void) {
    ClaySettings settings;
    memset(&settings, 0, sizeof(ClaySettings));
    settings.BatteryLowColor = GColorGreen;
    const char *themes[] = {THEME_LIGHT_STR, THEME_DARK_STR, THEME_CUSTOM_STR};
    for (size_t i = 0; i < ARRAY_LENGTH(themes); i++) {
        apply_theme_value(&settings, themes[i]);
        const GColor expected = theme_visible_color(GColorRed);
        TEST_ASSERT_EQUAL_HEX(expected.argb, theme_get_theme()->DisconnectedColor.argb);
    }
}

void test_presets_keep_the_custom_colors(void) {
    ClaySettings settings;
    memset(&settings, 0, sizeof(ClaySettings));
    settings.BackgroundColor = GColorRed;
    settings.TimeTextColor = GColorGreen;

    for (size_t i = 0; i < ARRAY_LENGTH(PRESETS); i++) {
        ClaySettings expected = settings;
        strcpy(expected.ThemeValue, PRESETS[i].value);
        apply_theme_value(&settings, PRESETS[i].value);
        TEST_ASSERT_EQUAL_MEMORY(&expected, &settings, sizeof(ClaySettings));

        apply_theme_value(&settings, THEME_CUSTOM_STR);
        TEST_ASSERT_EQUAL_HEX(GColorRed.argb, theme_get_theme()->BackgroundColor.argb);
        TEST_ASSERT_EQUAL_HEX(GColorGreen.argb, theme_get_theme()->TimeTextColor.argb);
    }
}

#if defined(PBL_COLOR)
// Relative luminance as defined by WCAG
static double luminance(const GColor color) {
    static const double LINEAR[] = {0.0, 0.0908, 0.4020, 1.0}; // sRGB 00, 55, AA and FF
    return 0.2126 * LINEAR[color.r] + 0.7152 * LINEAR[color.g] + 0.0722 * LINEAR[color.b];
}

static double contrast(const GColor a, const GColor b) {
    const double x = luminance(a);
    const double y = luminance(b);
    return x > y ? (x + 0.05) / (y + 0.05) : (y + 0.05) / (x + 0.05);
}

void test_presets_are_readable(void) {
    for (size_t i = 0; i < ARRAY_LENGTH(PRESETS); i++) {
        ClaySettings settings;
        memset(&settings, 0, sizeof(ClaySettings));
        apply_theme_value(&settings, PRESETS[i].value);
        const Theme *theme = theme_get_theme();
        TEST_ASSERT_EQUAL(PRESET, theme->CurrentThemeEnum);
        TEST_ASSERT_EQUAL_MEMORY(&PRESETS[i].colors, theme, sizeof(Theme));

        // All fields after the enum are colors
        const GColor *colors = &theme->BackgroundColor;
        const size_t color_count = (sizeof(Theme) - offsetof(Theme, BackgroundColor)) / sizeof(GColor);
        for (size_t k = 1; k < color_count; k++) {
            const size_t offset = offsetof(Theme, BackgroundColor) + k * sizeof(GColor);
            const bool is_graph = offset == offsetof(Theme, WeatherAxisTickColor)
                                  || offset == offsetof(Theme, WeatherIndicatorColor)
                                  || (offset >= offsetof(Theme, ForecastTempColorM10)
                                      && offset <= offsetof(Theme, ForecastRainColor100));
            char message[64];
            snprintf(message, sizeof(message), "%s, color %d", PRESETS[i].value, (int) k);
            TEST_ASSERT_EQUAL_MESSAGE(3, colors[k].a, message); // not forgotten
            TEST_ASSERT_TRUE_MESSAGE(contrast(colors[k], theme->BackgroundColor) >= (is_graph ? 3.0 : 4.5), message);
        }

        const bool is_dark = luminance(theme->BackgroundColor) < 0.18;
        TEST_ASSERT_EQUAL(is_dark ? DARK : LIGHT, PRESETS[i].monochrome_theme);
    }
}

#define COLOR_COUNT ((sizeof(Theme) - offsetof(Theme, BackgroundColor)) / sizeof(GColor))

static Theme adjusted_theme(const char *value, const int intensity, const int contrast_level) {
    ClaySettings settings;
    memset(&settings, 0, sizeof(ClaySettings));
    settings.ThemeIntensity = intensity;
    settings.ThemeContrast = contrast_level;
    apply_theme_value(&settings, value);
    return *theme_get_theme();
}

static double average_contrast(const Theme *theme) {
    double sum = 0;
    for (size_t k = 1; k < COLOR_COUNT; k++) {
        sum += contrast((&theme->BackgroundColor)[k], theme->BackgroundColor);
    }
    return sum / (COLOR_COUNT - 1);
}

// How far the levels are from gray
static int total_intensity(const Theme *theme) {
    int sum = 0;
    for (size_t k = 1; k < COLOR_COUNT; k++) {
        const GColor color = (&theme->BackgroundColor)[k];
        const int max = color.r > color.g ? (color.r > color.b ? color.r : color.b) : (color.g > color.b ? color.g : color.b);
        const int min = color.r < color.g ? (color.r < color.b ? color.r : color.b) : (color.g < color.b ? color.g : color.b);
        sum += max - min;
    }
    return sum;
}

static const char *adjustable_theme(const size_t index) {
    return index < ARRAY_LENGTH(PRESETS) ? PRESETS[index].value
                                         : (index == ARRAY_LENGTH(PRESETS) ? THEME_LIGHT_STR : THEME_DARK_STR);
}
#define ADJUSTABLE_THEME_COUNT (ARRAY_LENGTH(PRESETS) + 2)

void test_adjusted_themes_stay_readable(void) {
    for (size_t i = 0; i < ADJUSTABLE_THEME_COUNT; i++) {
        const Theme original = adjusted_theme(adjustable_theme(i), COLOR_INTENSITY_NORMAL, COLOR_CONTRAST_NORMAL);
        for (int intensity = COLOR_INTENSITY_MIN; intensity <= COLOR_INTENSITY_MAX; intensity++) {
            for (int level = COLOR_CONTRAST_NORMAL; level <= COLOR_CONTRAST_MAX; level++) {
                const Theme theme = adjusted_theme(adjustable_theme(i), intensity, level);
                for (size_t k = 1; k < COLOR_COUNT; k++) {
                    const double before = contrast((&original.BackgroundColor)[k], original.BackgroundColor);
                    const double after = contrast((&theme.BackgroundColor)[k], theme.BackgroundColor);
                    char message[80];
                    snprintf(message, sizeof(message), "%s, intensity %d, contrast %d, color %d: %.2f, before %.2f",
                             adjustable_theme(i), intensity, level, (int) k, after, before);
                    TEST_ASSERT_EQUAL_MESSAGE(3, (&theme.BackgroundColor)[k].a, message);
                    // The watch calculates in hundredths
                    TEST_ASSERT_TRUE_MESSAGE(after >= (before < 4.5 ? before : 4.5) - 0.02, message);
                }
            }
        }
    }
}

void test_every_contrast_step_has_an_effect(void) {
    for (size_t i = 0; i < ADJUSTABLE_THEME_COUNT; i++) {
        double previous = 0;
        for (int level = COLOR_CONTRAST_NORMAL; level <= COLOR_CONTRAST_MAX; level++) {
            const Theme theme = adjusted_theme(adjustable_theme(i), COLOR_INTENSITY_NORMAL, level);
            const double current = average_contrast(&theme);
            TEST_ASSERT_TRUE_MESSAGE(current > previous, adjustable_theme(i));
            previous = current;
        }
    }
}

void test_every_intensity_step_has_an_effect(void) {
    // Only the presets: the colors of LIGHT and DARK are mostly black, white and already vivid
    for (size_t i = 0; i < ARRAY_LENGTH(PRESETS); i++) {
        Theme previous = adjusted_theme(PRESETS[i].value, COLOR_INTENSITY_MIN, COLOR_CONTRAST_NORMAL);
        TEST_ASSERT_EQUAL_MESSAGE(0, total_intensity(&previous), PRESETS[i].value);
        for (int intensity = COLOR_INTENSITY_MIN + 1; intensity <= COLOR_INTENSITY_MAX; intensity++) {
            const Theme theme = adjusted_theme(PRESETS[i].value, intensity, COLOR_CONTRAST_NORMAL);
            char message[80];
            snprintf(message, sizeof(message), "%s, intensity %d: %d, before %d", PRESETS[i].value, intensity,
                     total_intensity(&theme), total_intensity(&previous));
            TEST_ASSERT_TRUE_MESSAGE(memcmp(&theme, &previous, sizeof(Theme)) != 0, message);
            TEST_ASSERT_TRUE_MESSAGE(total_intensity(&theme) >= total_intensity(&previous), message);
            previous = theme;
        }
    }
}

void test_custom_theme_is_not_adjusted(void) {
    ClaySettings settings;
    memset(&settings, 0, sizeof(ClaySettings));
    settings.BackgroundColor = GColorBlue;
    settings.TimeTextColor = GColorPictonBlue;
    settings.ThemeIntensity = COLOR_INTENSITY_MIN;
    settings.ThemeContrast = COLOR_CONTRAST_MAX;
    apply_theme_value(&settings, THEME_CUSTOM_STR);
    TEST_ASSERT_EQUAL_HEX(GColorBlue.argb, theme_get_theme()->BackgroundColor.argb);
    TEST_ASSERT_EQUAL_HEX(GColorPictonBlue.argb, theme_get_theme()->TimeTextColor.argb);
}
#else
void test_presets_are_light_or_dark_on_black_and_white_watches(void) {
    for (size_t i = 0; i < ARRAY_LENGTH(PRESETS); i++) {
        ClaySettings settings;
        memset(&settings, 0, sizeof(ClaySettings));
        const bool is_light = strstr(PRESETS[i].value, "_L") != NULL;
        apply_theme_value(&settings, is_light ? THEME_LIGHT_STR : THEME_DARK_STR);
        const Theme expected = *theme_get_theme();
        apply_theme_value(&settings, PRESETS[i].value);
        TEST_ASSERT_EQUAL_MEMORY(&expected, theme_get_theme(), sizeof(Theme));
    }
}
#endif

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_disconnected_color);
    RUN_TEST(test_presets_keep_the_custom_colors);
#if defined(PBL_COLOR)
    RUN_TEST(test_presets_are_readable);
    RUN_TEST(test_adjusted_themes_stay_readable);
    RUN_TEST(test_every_contrast_step_has_an_effect);
    RUN_TEST(test_every_intensity_step_has_an_effect);
    RUN_TEST(test_custom_theme_is_not_adjusted);
#else
    RUN_TEST(test_presets_are_light_or_dark_on_black_and_white_watches);
#endif
    RUN_TEST(test_set_theme_dark);
    RUN_TEST(test_set_theme_light);
    RUN_TEST(test_init_custom_theme);
    RUN_TEST(test_apply_theme_from_settings_light);
    RUN_TEST(test_apply_theme_from_settings_dark);
    RUN_TEST(test_apply_theme_from_settings_custom);
    RUN_TEST(test_apply_theme_from_settings_default);
    RUN_TEST(test_dark_colors_are_visible_on_black_and_white_watches);
    return UNITY_END();
}
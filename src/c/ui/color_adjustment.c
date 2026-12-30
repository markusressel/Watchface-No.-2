#include <pebble.h>
#include "color_adjustment.h"

#if defined(PBL_COLOR)
// The watch only has the levels 0 to 3 for each of red, green and blue
#define MAX_LEVEL 3

static int intensity_percent(const int intensity) {
    // A smaller step above 100 percent changes hardly any color, because of the few levels
    switch (intensity) {
        case COLOR_INTENSITY_MIN:
            return 0;
        case 2:
            return 50;
        case 4:
            return 200;
        case COLOR_INTENSITY_MAX:
            return 300;
        default:
            return 100;
    }
}

static int round_level(const int hundredths) {
    const int level = hundredths <= 0 ? 0 : (hundredths + 50) / 100;
    return level > MAX_LEVEL ? MAX_LEVEL : level;
}

// Moves the levels away from the gray of the same brightness, or towards it
static GColor change_intensity(GColor color, const int percent) {
    if (percent == 100) {
        return color;
    }
    const int gray = (2 * color.r + 5 * color.g + color.b) * 100 / 8;
    color.r = round_level(gray + (color.r * 100 - gray) * percent / 100);
    color.g = round_level(gray + (color.g * 100 - gray) * percent / 100);
    color.b = round_level(gray + (color.b * 100 - gray) * percent / 100);
    return color;
}

// Moves the levels towards white or black by the given number of thirds of the distance
static GColor change_brightness(GColor color, const bool brighter, const int thirds) {
    const int target = brighter ? MAX_LEVEL * 100 : 0;
    color.r = round_level(color.r * 100 + (target - color.r * 100) * thirds / 3);
    color.g = round_level(color.g * 100 + (target - color.g * 100) * thirds / 3);
    color.b = round_level(color.b * 100 + (target - color.b * 100) * thirds / 3);
    return color;
}

static GColor step_brightness(GColor color, const bool brighter) {
    const int step = brighter ? 1 : -1;
    color.r = round_level((color.r + step) * 100);
    color.g = round_level((color.g + step) * 100);
    color.b = round_level((color.b + step) * 100);
    return color;
}

// Relative luminance as defined by WCAG, from 0 to 10000
static int relative_luminance(const GColor color) {
    static const int LINEAR[] = {0, 908, 4020, 10000}; // sRGB 00, 55, AA and FF
    return (2126 * LINEAR[color.r] + 7152 * LINEAR[color.g] + 722 * LINEAR[color.b]) / 10000;
}

// Contrast ratio as defined by WCAG, in hundredths
static int contrast_ratio(const GColor a, const GColor b) {
    const int x = relative_luminance(a) + 500;
    const int y = relative_luminance(b) + 500;
    return x > y ? x * 100 / y : y * 100 / x;
}

void color_adjust(GColor *background, GColor *colors, const size_t color_count, const int intensity, const int contrast) {
    const int percent = intensity_percent(intensity);
    const int thirds = contrast > COLOR_CONTRAST_NORMAL && contrast <= COLOR_CONTRAST_MAX
                           ? contrast - COLOR_CONTRAST_NORMAL
                           : 0;
    const GColor old_background = *background;
    const bool is_background_dark = relative_luminance(old_background) < 1800;

    // More intensity is only for the content: on a stronger background, fewer colors would be readable
    const GColor new_background = percent < 100 ? change_intensity(old_background, percent) : old_background;
    *background = change_brightness(new_background, !is_background_dark, thirds);

    for (size_t i = 0; i < color_count; i++) {
        const GColor old_color = colors[i];
        const int old_contrast = contrast_ratio(old_color, old_background);
        const int min_contrast = old_contrast < 450 ? old_contrast : 450;

        GColor color = change_brightness(change_intensity(old_color, percent), is_background_dark, thirds);
        for (int step = 0; step < MAX_LEVEL && contrast_ratio(color, *background) < min_contrast; step++) {
            color = step_brightness(color, is_background_dark);
        }
        colors[i] = color;
    }
}
#endif

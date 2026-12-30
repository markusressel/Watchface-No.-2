#pragma once

#include <pebble.h>

#if defined(PBL_COLOR)
// Values of the setting ThemeIntensity
#define COLOR_INTENSITY_MIN 1 // gray
#define COLOR_INTENSITY_NORMAL 3 // the colors of the theme
#define COLOR_INTENSITY_MAX 5

// Values of the setting ThemeContrast
#define COLOR_CONTRAST_NORMAL 1 // the colors of the theme
#define COLOR_CONTRAST_MAX 3

// Adjusts the colors drawn on a background, and the background itself. Every color keeps a contrast of 4.5:1 (WCAG)
// to the background, or its previous contrast if that was lower.
void color_adjust(GColor *background, GColor *colors, size_t color_count, int intensity, int contrast);
#endif

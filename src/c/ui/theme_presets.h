#pragma once

#include "theme.h"

// A theme with fixed colors. Every palette has a preset with a light and one with a dark background.
typedef struct ThemePreset {
    // Stored in the settings and sent by the phone, see the options of "Theme" in configPage.js. Never change it.
    char value[sizeof(((ClaySettings *) 0)->ThemeValue)];
    // LIGHT or DARK, shown instead of the preset on black and white watches
    enum ThemeEnum monochrome_theme;
#if defined(PBL_COLOR)
    Theme colors;
#endif
} ThemePreset;

// Returns the preset with the given value of the setting, or NULL if there is none
const ThemePreset *theme_preset_find(const char *value);

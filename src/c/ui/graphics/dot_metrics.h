#pragma once
#include <pebble.h>

#include "../../settings/clay_settings.h"

// Number of dot rows in the 5x5 matrix used by the dotted font and the battery bar
#define DOT_MATRIX_ROWS 5

// How dots are placed on the pixel grid
typedef enum DottedTextRenderingMode {
    DOTTED_TEXT_RENDERING_MODE_PIXEL_PERFECT = 0,
    DOTTED_TEXT_RENDERING_MODE_SUBPIXEL = 1,
} DottedTextRenderingMode;

// Unscaled dot size and gaps between dots
typedef struct DotBaseMetrics {
    int dot_width;
    int dot_height;
    int gap_horizontal;
    int gap_vertical;
} DotBaseMetrics;

// Dot size and gaps as they are drawn, whole numbers in PIXEL_PERFECT mode
typedef struct DotMetrics {
    float scale;
    float dot_width;
    float dot_height;
    float gap_horizontal;
    float gap_vertical;
} DotMetrics;

// Returns the dot size and gaps configured by the user
DotBaseMetrics dot_metrics_base_from_settings(const ClaySettings *settings);

// Scales the base metrics
//
// @param base              Unscaled metrics
// @param auto_scale        Fit the matrix rows into available_height instead of using manual_scale
// @param manual_scale      Scale factor used without auto_scale
// @param available_height  Height available for the matrix rows in pixels
// @param mode              Rendering mode (PIXEL_PERFECT or SUBPIXEL)
DotMetrics dot_metrics_scale(
    DotBaseMetrics base,
    bool auto_scale,
    float manual_scale,
    int available_height,
    DottedTextRenderingMode mode
);

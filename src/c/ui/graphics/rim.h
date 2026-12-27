#pragma once
#include <pebble.h>

// Dots along the rim of a round screen, at the positions of the minutes of an analog clock
#define RIM_DOT_COUNT 60

// Returns the size of the dots for the settings of the user, limited to the space next to the rows
int rim_dot_size(int dot_width, bool auto_scale, float manual_scale);

// Draws `count` dots clockwise, starting at minute `first`
//
// @param bounds        Bounds of the whole screen
// @param dot_size      Width and height of the dots
// @param max_dot_size  Size of the largest dots along the rim. Dots with the same value are on the same circle.
void rim_draw_dots(
    GContext *ctx,
    GRect bounds,
    int first,
    int count,
    int dot_size,
    int max_dot_size,
    GColor color
);

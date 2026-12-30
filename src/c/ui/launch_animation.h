#pragma once

#include <pebble.h>

// A short animation when the watchface is shown again, for example after leaving the menu or dismissing a notification:
// a light runs along the battery level, the forecast, the seconds and the rings, and makes their dots glow. It runs on
// top of the finished image, because the system shows the first one for about 300 ms, in which nothing can be drawn.
// Nothing is redrawn between the animations.

// Starts to listen for the watchface being shown
void launch_animation_init(Window *window);

void launch_animation_deinit();

// Returns how much something glows at the moment: 0 (not at all) to 2
//
// @param position  Position along the way of the light
// @param length    Length of its way
int launch_animation_glow_level(int position, int length);

#if defined(PBL_COLOR)
// Returns the color of the glow around something of the given color
GColor launch_animation_glow_color(GColor color, int level);
#endif

// Lets everything in an area of the layer glow that has been drawn before. The light runs along its width.
void launch_animation_draw_glow(GContext *ctx, const Layer *layer, GRect area, bool to_left);

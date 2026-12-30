#pragma once

#include <pebble.h>

// A short animation when the watchface is shown again, for example after leaving the menu or dismissing a notification:
// the battery, the forecast, the seconds and the rings fill up. Nothing is redrawn in between.

// Starts to listen for the watchface being shown, and prepares the first animation
void launch_animation_init(Window *window);

void launch_animation_deinit();

// Returns the part of a value that is filled at the moment, the whole value if the animation isn't running
int launch_animation_fill(int value);

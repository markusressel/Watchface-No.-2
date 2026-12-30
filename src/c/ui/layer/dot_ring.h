#pragma once
#include <pebble.h>

// Rings of dots along the rim that show the battery, the progress to the step goal or the seconds, see
// ClaySettings.DotRings.
// Only exists on round screens, these functions do nothing on all others.

void dot_ring_create(Layer *parent_layer);

void dot_ring_destroy();

// Redraws the rings, call it when a value that they show changes
void dot_ring_update();

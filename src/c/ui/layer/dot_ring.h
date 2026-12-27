#pragma once
#include <pebble.h>

// Ring of dots along the rim that shows the battery or the progress to the step goal, see ClaySettings.DotRing.
// Only exists on round screens, these functions do nothing on all others.

void dot_ring_create(Layer *parent_layer);

void dot_ring_destroy();

// Redraws the ring, call it when the battery level or the step count changes
void dot_ring_update();

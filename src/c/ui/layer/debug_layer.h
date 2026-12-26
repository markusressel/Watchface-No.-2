#pragma once

#include <pebble.h>

void debug_layer_add_border(Layer *layer);

// Destroys the borders of all layers. Pebble doesn't destroy child layers together with their parent, and a child
// must not outlive it: call this before destroying any layer that can have a border.
void debug_layer_destroy_all_borders(void);

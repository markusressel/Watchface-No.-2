#pragma once

#include <pebble.h>
#include "watch_layout.h"

void ui_state_init(Window *window);

void ui_state_deinit();

void ui_state_create_layers(WatchLayout *layout);

void ui_state_destroy_layers();

// Calls `callback` with the layer of every row that shows the given widget
void ui_state_for_each_layer(WidgetId widget, void (*callback)(Layer *layer));

#pragma once

#include <pebble.h>
#include "../settings/clay_settings.h"

void window_load(Window *window);

void window_unload(Window *window);

// Apply changed settings by building the layout and all layers again
void window_reload_layout(ClaySettings *settings, Window *window);

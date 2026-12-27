#pragma once

#include <pebble.h>
#include "layer_factory.h"
#include "../settings/widget_id.h"

// Everything the layout needs to know about a widget
typedef struct WidgetDescriptor {
    Layer *(*create)(LayerBuilder builder);
    void (*destroy)(Layer *layer);
    // Only used on rectangular screens, on round ones the circle determines the position
    uint8_t x; // left edge of the layer (pixels from screen left)
    uint8_t width_margin; // total horizontal pixels subtracted from screen width
} WidgetDescriptor;

// Indexed by WidgetId
extern const WidgetDescriptor WIDGET_TABLE[WIDGET_COUNT];

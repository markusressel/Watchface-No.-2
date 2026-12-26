#pragma once

#include <pebble.h>
#include "layer/dotted_text_layer.h"

typedef struct {
    Layer *parent;
    GRect bounds;
} LayerBuilder;

LayerBuilder layer_builder_from_rect(Layer *parent, GRect bounds);

DottedTextLayer *layer_factory_create_dotted_text_layer(
    LayerBuilder builder,
    GColor text_color,
    HorizontalAlignment horizontal_alignment,
    VerticalAlignment vertical_alignment,
    const char *initial_text
);

Layer *layer_factory_create_custom_layer(
    LayerBuilder builder,
    LayerUpdateProc update_proc
);

Layer *layer_factory_create_custom_layer_with_data(
    LayerBuilder builder,
    LayerUpdateProc update_proc,
    size_t data_size
);

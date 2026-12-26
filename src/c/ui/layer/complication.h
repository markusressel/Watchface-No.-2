#pragma once
#include "../../ui/layer_factory.h"

// Set the texts of all complication rows from top to bottom, one per line, and update the layers
void complication_set_texts(const char *texts);

// create the layer (returns the created layer)
Layer *create_complication_layer(LayerBuilder builder);

// destroy the layer
void destroy_complication_layer(Layer *layer);

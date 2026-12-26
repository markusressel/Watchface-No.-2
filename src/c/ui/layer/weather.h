#pragma once

#include "../../ui/layer_factory.h"

// update all weather layer instances
void update_weather();

// create the layer (returns the created layer)
Layer *create_weather_layer(LayerBuilder builder);

// destroy the layer
void destroy_weather_layer(Layer * layer);

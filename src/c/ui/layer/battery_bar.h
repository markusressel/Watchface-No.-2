#pragma once
#include "../../ui/layer_factory.h"

// update all battery bar layer instances (called by listeners)
void update_battery_bar();

// create the layer (returns the created layer)
Layer *create_battery_bar_layer(LayerBuilder builder);

// destroy the layer
void destroy_battery_bar_layer(Layer * layer);

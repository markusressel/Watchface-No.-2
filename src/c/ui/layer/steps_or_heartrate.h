#pragma once
#include "../../ui/layer_factory.h"

// Shows the steps of today, but the heart rate during an activity

// update all instances (called by listeners)
void update_steps_or_heartrate();

// create the layer (returns the created layer)
Layer *create_steps_or_heartrate_layer(LayerBuilder builder);

// destroy the layer
void destroy_steps_or_heartrate_layer(Layer *layer);

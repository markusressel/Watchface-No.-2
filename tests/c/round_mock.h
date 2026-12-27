#pragma once

// Mocks for tests that draw on a round screen of 260x260 pixels, include it after pebble.h
#include <math.h>

#define TRIG_MAX_RATIO 0xffff
#define TRIG_MAX_ANGLE 0x10000

static int32_t sin_lookup(const int32_t angle) {
    return (int32_t) (sin(angle * 2 * M_PI / TRIG_MAX_ANGLE) * TRIG_MAX_RATIO);
}

static int32_t cos_lookup(const int32_t angle) {
    return (int32_t) (cos(angle * 2 * M_PI / TRIG_MAX_ANGLE) * TRIG_MAX_RATIO);
}

static GRect round_layer_get_bounds(const Layer *layer) {
    (void) layer;
    return GRect(0, 0, 260, 260);
}
#define layer_get_bounds round_layer_get_bounds

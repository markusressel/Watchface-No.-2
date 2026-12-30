#pragma once

// Mock of launch_animation.h for the tests of the code that glows
#include "../../src/c/ui/launch_animation.h"

static GRect s_mock_glow_area = {0};
static bool s_mock_glow_to_left = false;
static int s_mock_glow_level = 0;

int launch_animation_glow_level(const int position, const int length) { return s_mock_glow_level; }

#if defined(PBL_COLOR)
GColor launch_animation_glow_color(const GColor color, const int level) { return color; }
#endif

void launch_animation_draw_glow(GContext *ctx, const Layer *layer, const GRect area, const bool to_left) {
    s_mock_glow_area = area;
    s_mock_glow_to_left = to_left;
}

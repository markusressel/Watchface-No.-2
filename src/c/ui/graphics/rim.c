#include "rim.h"

#if defined(PBL_ROUND)

#define RIM_PADDING 1
#define MAX_DOT_SIZE 5

int rim_dot_size(const int dot_width, const bool auto_scale, const float manual_scale) {
    // There is no row height to fit into, so auto scale means unscaled here
    const float scale = auto_scale ? 1.0f : manual_scale;
    const int dot_size = (int) (dot_width * scale + 0.5f);
    if (dot_size < 1) {
        return 1;
    }
    return dot_size > MAX_DOT_SIZE ? MAX_DOT_SIZE : dot_size;
}

int rim_ring_distance(const int max_dot_size) {
    return max_dot_size + 3;
}

void rim_draw_dots(
    GContext *ctx,
    const GRect bounds,
    const int ring,
    const int first,
    const int count,
    const int dot_size,
    const int max_dot_size,
    const GColor color
) {
    graphics_context_set_fill_color(ctx, color);
    // Distance between the centers of the screen and a dot, whose corners must not reach the rim
    const int radius = bounds.size.w / 2 - RIM_PADDING - (max_dot_size * 3 + 3) / 4
        - ring * rim_ring_distance(max_dot_size);
    for (int i = 0; i < count; i++) {
        const int32_t angle = TRIG_MAX_ANGLE * ((first + i) % RIM_DOT_COUNT) / RIM_DOT_COUNT;
        const int x = bounds.size.w / 2 + sin_lookup(angle) * radius / TRIG_MAX_RATIO;
        const int y = bounds.size.h / 2 - cos_lookup(angle) * radius / TRIG_MAX_RATIO;
        graphics_fill_rect(ctx, GRect(x - dot_size / 2, y - dot_size / 2, dot_size, dot_size), 0, GCornerNone);
    }
}

#endif

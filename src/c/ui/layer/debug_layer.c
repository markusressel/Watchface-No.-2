#include "debug_layer.h"

// The borders form a linked list, each one stores the previously created border in its layer data
static Layer *s_last_border = NULL;

static void debug_border_update_proc(Layer *layer, GContext *ctx) {
    graphics_context_set_stroke_color(ctx, GColorRed);
    graphics_draw_rect(ctx, layer_get_bounds(layer));
}

void debug_layer_add_border(Layer *layer) {
    // A border layer that draws exactly over the target layer's bounds
    Layer *border = layer_create_with_data(layer_get_bounds(layer), sizeof(Layer *));
    if (!border) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to create debug border layer!");
        return;
    }
    *(Layer **) layer_get_data(border) = s_last_border;
    s_last_border = border;
    layer_set_update_proc(border, debug_border_update_proc);

    // Add the border as a child of the target layer so it draws on top
    layer_add_child(layer, border);
}

void debug_layer_destroy_all_borders(void) {
    while (s_last_border) {
        Layer *border = s_last_border;
        s_last_border = *(Layer **) layer_get_data(border);
        layer_destroy(border);
    }
}

#include "status.h"

#include "debug_layer.h"
#include "../layer_factory.h"
#include "../theme.h"
#include "../graphics/rim.h"
#include "../../settings/clay_settings.h"
#include "../../system/phone_connection.h"

#define STATUS_SEGMENTS 3
#define STATUS_PADDING 2

#define STATUS_SEGMENT_PHONE_CONNECTION 1

#if defined(PBL_ROUND)
// The marker is a dotted arc around the left end of the horizontal axis
#define MARKER_DOT_COUNT 11
#define MARKER_FIRST_DOT (RIM_DOT_COUNT * 3 / 4 - MARKER_DOT_COUNT / 2)
#endif

static Layer *s_status_layer = NULL;

#if !defined(PBL_ROUND)
static int status_layer_dot_width() {
    const ClaySettings *settings = clay_get_settings();
    // There is no row height to fit into, so auto scale means unscaled here
    const float scale = settings->DotAutoScale ? 1.0f : settings->DotScaleFactor;
    const int dot_width = (int) (settings->DotWidth * scale + 0.5f);
    return dot_width < 1 ? 1 : dot_width;
}
#endif

static GColor status_layer_determine_segment_color(int i) {
    // Center segment (index 1) is used for "disconnected from phone" status.
    if (i == STATUS_SEGMENT_PHONE_CONNECTION) {
        bool connected = phone_connection_is_connected();
        if (!connected) {
            return theme_get_theme()->DisconnectedColor;
        }
    }

    return GColorClear;
}

#if !defined(PBL_ROUND)
static void status_layer_draw_segment(GContext *ctx, int i, int dot_width, int segment_height, GColor color) {
    graphics_context_set_fill_color(ctx, color);
    const int y = i * (segment_height + STATUS_PADDING);
    // Draw a solid line with dot_width
    GRect segment_bounds = GRect(0, y, dot_width, segment_height);
    graphics_fill_rect(ctx, segment_bounds, 0, GCornerNone);
}
#endif

static void status_layer_update_proc(Layer *layer, GContext *ctx) {
    GRect bounds = layer_get_bounds(layer);

#if defined(PBL_ROUND)
    const GColor color = status_layer_determine_segment_color(STATUS_SEGMENT_PHONE_CONNECTION);
    if (!gcolor_equal(color, GColorClear)) {
        const ClaySettings *settings = clay_get_settings();
        const int dot_size = rim_dot_size(settings->DotWidth, settings->DotAutoScale, settings->DotScaleFactor);
        rim_draw_dots(ctx, bounds, 0, MARKER_FIRST_DOT, MARKER_DOT_COUNT, dot_size, dot_size, color);
    }
#else
    const int dot_width = status_layer_dot_width();

    // Total height available for segments after accounting for padding
    const int available_height = bounds.size.h - (STATUS_PADDING * (STATUS_SEGMENTS - 1));
    const int segment_height = available_height / STATUS_SEGMENTS;

    for (int i = 0; i < STATUS_SEGMENTS; i++) {
        GColor color = status_layer_determine_segment_color(i);
        if (!gcolor_equal(color, GColorClear)) {
            status_layer_draw_segment(ctx, i, dot_width, segment_height, color);
        }
    }
#endif
}

Layer *status_layer_create(Layer *parent_layer) {
    GRect parent_bounds = layer_get_bounds(parent_layer);

#if defined(PBL_ROUND)
    GRect bounds = parent_bounds;
#else
    // Optimized Bounds: only as wide as the dot_width
    GRect bounds = GRect(0, 0, status_layer_dot_width(), parent_bounds.size.h);
#endif

    LayerBuilder builder = (LayerBuilder){
        .parent = parent_layer,
        .bounds = bounds,
    };

    s_status_layer = layer_factory_create_custom_layer(builder, status_layer_update_proc);
    return s_status_layer;
}

void status_layer_destroy() {
    if (s_status_layer) {
        // This layer is destroyed before the ones in ui_state.c, so its border has to go first
        debug_layer_destroy_all_borders();
        layer_destroy(s_status_layer);
        s_status_layer = NULL;
    }
}

void status_layer_update() {
    if (s_status_layer) {
        layer_mark_dirty(s_status_layer);
    }
}

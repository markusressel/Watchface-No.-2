#include "dot_ring.h"

#if defined(PBL_ROUND)

#include "../graphics/rim.h"
#include "../layer_factory.h"
#include "../theme.h"
#include "../launch_animation.h"
#include "../../settings/dot_rings.h"
#include "../../system/battery_listener.h"
#include "../../system/health_listener.h"
#include "../../system/tick_listener.h"

static Layer *s_ring_layer = NULL;

// Number of dots that stand for `value`. Rounded down, so that the ring is only full when the maximum is reached, but
// anything above 0 is visible.
static int lit_dot_count(const int value, const int maximum) {
    if (value <= 0 || maximum <= 0) {
        return 0;
    }
    if (value >= maximum) {
        return RIM_DOT_COUNT;
    }
    const int count = value * RIM_DOT_COUNT / maximum;
    return count < 1 ? 1 : count;
}

static int seconds_dot_count() {
    if (!tick_listener_shows_seconds()) {
        return 0;
    }
    const time_t now = time(NULL);
    // The ring is full in the last second of a minute
    const int count = localtime(&now)->tm_sec + 1;
    return count > RIM_DOT_COUNT ? RIM_DOT_COUNT : count;
}

static void draw_ring(GContext *ctx, const GRect bounds, const int ring, const DotRingContent content) {
    const ClaySettings *settings = clay_get_settings();
    const Theme *theme = theme_get_theme();

    int lit_dots;
    GColor color;
    if (content == DOT_RING_STEPS) {
        lit_dots = lit_dot_count(health_get_step_count(), settings->StepGoal);
        color = theme->StepcountTextColor;
    } else if (content == DOT_RING_SECONDS) {
        lit_dots = seconds_dot_count();
        color = theme->TimeTextColor;
    } else {
        const int level = battery_get_level();
        lit_dots = lit_dot_count(level, 100);
        color = level <= settings->LowBatteryThreshold ? theme->BatteryLowColor : theme->BatteryFillColor;
    }

    // The remaining dots are smaller, which is visible with every theme
    const int dot_size = rim_dot_size(settings->DotWidth, settings->DotAutoScale, settings->DotScaleFactor);
    const int small_dot_size = dot_size > 2 ? dot_size / 3 : 1;
    for (int i = 0; i < lit_dots; i++) {
        const int glow_level = launch_animation_glow_level(i, lit_dots);
        if (glow_level > 0) {
            const GColor glow_color = launch_animation_glow_color(color, glow_level);
            rim_draw_dots(ctx, bounds, ring, i, 1, dot_size + 2, dot_size, glow_color);
        }
    }
    rim_draw_dots(ctx, bounds, ring, 0, lit_dots, dot_size, dot_size, color);
    rim_draw_dots(ctx, bounds, ring, lit_dots, RIM_DOT_COUNT - lit_dots, small_dot_size, dot_size, color);
}

static void ring_update_proc(Layer *layer, GContext *ctx) {
    const GRect bounds = layer_get_bounds(layer);
    int ring = 0;
    for (int i = 0; i < DOT_RING_MAX_COUNT; i++) {
        const DotRingContent content = clay_get_settings()->DotRings[i];
        // A ring that is turned off doesn't leave a gap
        if (content != DOT_RING_OFF) draw_ring(ctx, bounds, ring++, content);
    }
}

void dot_ring_create(Layer *parent_layer) {
    if (dot_rings_count() == 0) {
        return;
    }
    const LayerBuilder builder = layer_builder_from_rect(parent_layer, layer_get_bounds(parent_layer));
    s_ring_layer = layer_factory_create_custom_layer(builder, ring_update_proc);
}

void dot_ring_destroy() {
    if (s_ring_layer) {
        layer_destroy(s_ring_layer);
        s_ring_layer = NULL;
    }
}

void dot_ring_update() {
    if (s_ring_layer) {
        layer_mark_dirty(s_ring_layer);
    }
}

#else

void dot_ring_create(Layer *parent_layer) {
    (void) parent_layer;
}

void dot_ring_destroy() {
}

void dot_ring_update() {
}

#endif

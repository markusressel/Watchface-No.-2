#include "battery_bar.h"

#include "dotted_text_layer.h"
#include "../graphics/dot_metrics.h"
#include "../../system/battery_listener.h"
#include "../../ui/theme.h"
#include "../../settings/clay_settings.h"
#include "../../ui/layer_factory.h"
#include "../ui_state.h"
#include "../launch_animation.h"

// Row of the dot matrix that contains the fill level and the tip pole
#define BATTERY_FILL_ROW 2

static int s_active_battery_layers = 0;

// temporary variable used for animation (global state - shared by all layers)
static int s_current_battery_level;

// battery charging animation callbacks
static AnimationImplementation battery_charging_anim_impl;

static Animation *charging_animation;

// battery charging animation durations
static int s_battery_charging_animation_duration_ms = 2000;
// delay between a full battery charging animation cycle
static int s_battery_charging_animation_delay_ms = 600;
static const uint32_t s_battery_charging_animation_repeat_count = ANIMATION_PLAY_COUNT_INFINITE;

static void draw_battery_fill(int percent) {
    s_current_battery_level = percent;
    // Mark all battery layers as dirty
    ui_state_for_each_layer(WIDGET_BATTERY_BAR, layer_mark_dirty);
}

// update battery charging animation
static void batteryChargingAnimUpdate(Animation *animation, const AnimationProgress progress) {
    const int progress_percent = (progress * 100 / ANIMATION_NORMALIZED_MAX);
    // calculate animation fill rate
    const int level = battery_get_level();
    const int fill_percent = level + (progress_percent * (100 - level) / 100);

    draw_battery_fill(fill_percent);
}

// draw the battery layer, aligned to the top right
static void battery_update_proc(Layer *layer, GContext *ctx) {
    const GRect bounds = layer_get_bounds(layer);
    const ClaySettings *settings = clay_get_settings();
    const Theme *theme = theme_get_theme();
    const DotMetrics dots = dot_metrics_scale(
        dot_metrics_base_from_settings(settings),
        settings->DotAutoScale,
        settings->DotScaleFactor,
        bounds.size.h
    );
    // They are whole numbers
    const int dot_width = (int) dots.dot_width;
    const int dot_height = (int) dots.dot_height;
    const int step_x = dot_width + (int) dots.gap_horizontal;
    const int step_y = dot_height + (int) dots.gap_vertical;

    const int column_count = (bounds.size.w + (int) dots.gap_horizontal) / step_x;
    if (column_count < 5) return;

    // The columns are counted from the right, the leftmost one is the tip pole
    const int used_width = column_count * step_x - (int) dots.gap_horizontal;
    const int right_x = row_content_x(bounds.size.w, used_width) + used_width - dot_width;
    const int tip_column = column_count - 1;
    const int left_border_column = column_count - 2;

    graphics_context_set_fill_color(ctx, theme->BatteryOutlineColor);
    for (int row = 0; row < DOT_MATRIX_ROWS; row++) {
        const bool is_edge = row == 0 || row == DOT_MATRIX_ROWS - 1;
        for (int column = 0; column < column_count; column++) {
            const bool is_outline = column == tip_column
                                        ? row == BATTERY_FILL_ROW
                                        : is_edge || column == 0 || column == left_border_column;
            if (is_outline) {
                const GRect dot = GRect(right_x - column * step_x, row * step_y, dot_width, dot_height);
                graphics_fill_rect(ctx, dot, 0, GCornerNone);
            }
        }
    }

    const bool is_low = s_current_battery_level <= settings->LowBatteryThreshold;
    graphics_context_set_fill_color(ctx, is_low ? theme->BatteryLowColor : theme->BatteryFillColor);
    const int fill_dots = (s_current_battery_level * (column_count - 5)) / 100;
    for (int i = 0; i < fill_dots; i++) {
        const GRect dot = GRect(right_x - (i + 2) * step_x, BATTERY_FILL_ROW * step_y, dot_width, dot_height);
        graphics_fill_rect(ctx, dot, 0, GCornerNone);
    }
    const int level_x = right_x - (fill_dots + 1) * step_x;
    const int level_width = fill_dots * step_x - (int) dots.gap_horizontal;
    launch_animation_draw_glow(ctx, layer, GRect(level_x, BATTERY_FILL_ROW * step_y, level_width, dot_height), true);
}

static void destroy_battery_charging_animation() {
    // This also unschedules the animation. Don't call animation_unschedule() before: it already destroys the
    // animation, which makes the handle invalid.
    animation_destroy(charging_animation);
    charging_animation = NULL;

    // show the real level instead of the last animated one
    s_current_battery_level = battery_get_level();
}

static void initialize_battery_charging_animation() {
    battery_charging_anim_impl.update = batteryChargingAnimUpdate;

    charging_animation = animation_create();
    animation_set_duration(charging_animation, s_battery_charging_animation_duration_ms);
    animation_set_delay(charging_animation, s_battery_charging_animation_delay_ms);
    animation_set_curve(charging_animation, AnimationCurveLinear);
    animation_set_implementation(charging_animation, &battery_charging_anim_impl);
    animation_set_play_count(charging_animation, s_battery_charging_animation_repeat_count);

    animation_schedule(charging_animation);
}

static void ensure_battery_animation_state(void) {
    // Without a visible battery bar the animation would only drain the battery
    if (battery_is_charging() && s_active_battery_layers > 0) {
        if (!charging_animation) {
            initialize_battery_charging_animation();
        }
    } else {
        if (charging_animation) {
            destroy_battery_charging_animation();
        }
    }
}

void update_battery_bar() {
    ensure_battery_animation_state();

    // update current battery level
    s_current_battery_level = battery_get_level();

    // Update all battery layers (and redraw)
    ui_state_for_each_layer(WIDGET_BATTERY_BAR, layer_mark_dirty);
}

Layer *create_battery_bar_layer(LayerBuilder builder) {
    const ClaySettings *settings = clay_get_settings();
    int original_width = builder.bounds.size.w;
    int new_width = (original_width * settings->BatteryWidth) / 100;
    if (new_width < 1) {
        new_width = 1;
    }

    builder.bounds.origin.x += row_content_x(original_width, new_width);
    builder.bounds.size.w = new_width;

    Layer *layer = layer_factory_create_custom_layer(builder, battery_update_proc);
    if (!layer) {
        return NULL;
    }
    s_active_battery_layers++;

    // ensure animation state is correct
    ensure_battery_animation_state();

    // update on create
    layer_mark_dirty(layer);

    return layer;
}

void destroy_battery_bar_layer(Layer *layer) {
    s_active_battery_layers--;

    // Only destroy animation if this is the last battery layer
    if (s_active_battery_layers <= 0) {
        if (charging_animation) {
            destroy_battery_charging_animation();
        }
    }

    layer_destroy(layer);
}

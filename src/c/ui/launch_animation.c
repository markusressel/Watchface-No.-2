#include "launch_animation.h"

#include "../settings/clay_settings.h"

#define DURATION_MS 400
// The animation waits until the system has finished to reveal the watchface, but not longer than this
#define REVEAL_TIMEOUT_MS 2000

static Window *s_window = NULL;
static Animation *s_animation = NULL; // NULL if it isn't running
static int s_elapsed_ms = 0;

static void redraw() {
    if (s_window) layer_mark_dirty(window_get_root_layer(s_window));
}

static void update(Animation *animation, const AnimationProgress progress) {
    s_elapsed_ms = (int) (progress * DURATION_MS / ANIMATION_NORMALIZED_MAX);
    redraw();
}

static void teardown(Animation *animation) {
    s_animation = NULL;
    redraw();
}

static const AnimationImplementation IMPLEMENTATION = {.update = update, .teardown = teardown};

static void start(const uint32_t delay_ms) {
    if (s_animation) {
        animation_unschedule(s_animation); // calls teardown()
    }
    const BatteryChargeState battery = battery_state_service_peek();
    if (!battery.is_charging && battery.charge_percent <= clay_get_settings()->LowBatteryThreshold) {
        return;
    }
    s_elapsed_ms = 0;
    s_animation = animation_create();
    animation_set_delay(s_animation, delay_ms);
    animation_set_duration(s_animation, DURATION_MS);
    animation_set_curve(s_animation, AnimationCurveLinear);
    animation_set_implementation(s_animation, &IMPLEMENTATION);
    animation_schedule(s_animation);
    redraw(); // nothing is filled during the delay
}

// The system starts to reveal the watchface
static void will_focus_handler(const bool in_focus) {
    if (in_focus) start(REVEAL_TIMEOUT_MS);
}

// The watchface is completely visible or covered
static void did_focus_handler(const bool in_focus) {
    if (in_focus) start(0);
}

void launch_animation_init(Window *window) {
    s_window = window;
    app_focus_service_subscribe_handlers((AppFocusHandlers) {
        .will_focus = will_focus_handler,
        .did_focus = did_focus_handler,
    });
    start(REVEAL_TIMEOUT_MS);
}

void launch_animation_deinit() {
    app_focus_service_unsubscribe();
    s_window = NULL;
    if (s_animation) {
        animation_unschedule(s_animation);
    }
}

int launch_animation_fill(const int value) {
    if (!s_animation) {
        return value;
    }
    // Slows down at the end
    const int remaining = DURATION_MS - s_elapsed_ms;
    return value - value * remaining / DURATION_MS * remaining / DURATION_MS;
}

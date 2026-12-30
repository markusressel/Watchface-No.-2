#include <pebble.h>
#include "backlight.h"

static AppTimer *s_timeout_timer = NULL; // only set while the light is kept on

// Returns to the automatic control. That switches the light off at once, even if a button has just turned it on, so it is
// turned on again for the time that it normally stays on.
static void release_light() {
    light_enable(false);
    light_enable_interaction();
}

static void on_timeout(void *data) {
    s_timeout_timer = NULL;
    release_light();
}

void backlight_keep_on(const bool on) {
    const bool was_on = s_timeout_timer != NULL;
    if (was_on) {
        app_timer_cancel(s_timeout_timer);
        s_timeout_timer = NULL;
    }
    if (on) {
        light_enable(true);
        s_timeout_timer = app_timer_register(BACKLIGHT_TIMEOUT_MS, on_timeout, NULL);
    } else if (was_on) {
        release_light();
    }
}

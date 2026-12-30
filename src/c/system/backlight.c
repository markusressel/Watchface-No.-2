#include <pebble.h>
#include "backlight.h"

static AppTimer *s_timeout_timer = NULL;

static void on_timeout(void *data) {
    s_timeout_timer = NULL;
    light_enable(false);
}

void backlight_keep_on(const bool on) {
    if (s_timeout_timer != NULL) {
        app_timer_cancel(s_timeout_timer);
        s_timeout_timer = NULL;
    }
    // "false" doesn't turn it off, but returns to the automatic control
    light_enable(on);
    if (on) {
        s_timeout_timer = app_timer_register(BACKLIGHT_TIMEOUT_MS, on_timeout, NULL);
    }
}

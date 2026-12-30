#include <pebble.h>
#include "tick_listener.h"
#include "../ui/layer/dot_ring.h"
#include "../ui/layer/time.h"
#include "../ui/layer/date.h"
#include "../ui/layer/steps_or_heartrate.h"
#include "../ui/layer/weather_forecast.h"
#include "../weather/weather_data.h"
#include "../settings/dot_rings.h"

// How long the seconds are shown after a movement
#define SECONDS_DURATION_MS 10000

static bool registered = false;
static bool s_shows_seconds = false;
static AppTimer *s_hide_seconds_timer = NULL;

static void update_time_and_seconds() {
    update_time_layer();
    if (dot_rings_contain(DOT_RING_SECONDS)) dot_ring_update();
}

// Method to react to tickHandler events (time changes)
static void tick_handler(tm *tick_time, TimeUnits units_changed) {
    (void) tick_time;
    APP_LOG(APP_LOG_LEVEL_DEBUG, "updating time & date");

    // The first tick after subscribing reports no changed units, even if the day changed in the meantime
    if (units_changed == 0 || (units_changed & DAY_UNIT)) {
        update_date();
    }

    update_time_and_seconds();

    // With the seconds this is called every second, but the weather only changes with the minute
    if (units_changed & MINUTE_UNIT) {
        weather_tick_update();
        weather_forecast_tick_update();
        update_steps_or_heartrate(); // there is no event for the end of an activity
    }
}

bool tick_listener_shows_seconds() {
    return s_shows_seconds;
}

static void subscribe(const bool with_seconds) {
    s_shows_seconds = with_seconds;
    tick_timer_service_subscribe(with_seconds ? SECOND_UNIT : MINUTE_UNIT, tick_handler);
}

static void hide_seconds(void *data) {
    (void) data;
    s_hide_seconds_timer = NULL;
    subscribe(false);
    update_time_and_seconds();
}

static void show_seconds_for_a_while() {
    if (s_hide_seconds_timer) {
        app_timer_cancel(s_hide_seconds_timer);
    } else {
        subscribe(true);
        update_time_and_seconds();
    }
    s_hide_seconds_timer = app_timer_register(SECONDS_DURATION_MS, hide_seconds, NULL);
}

// Called for the same movements of the wrist that turn on the backlight, and when the watch is tapped
static void movement_handler(const AccelAxisType axis, const int32_t direction) {
    (void) axis;
    (void) direction;
    show_seconds_for_a_while();
}

void register_tick_listener() {
    if (registered) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "ignoring register tick listener");
        return;
    }

    APP_LOG(APP_LOG_LEVEL_DEBUG, "registering tick listener");
    const SecondsMode mode = dot_rings_get_seconds_mode();
    subscribe(mode == SECONDS_ALWAYS);
    if (mode == SECONDS_ON_MOVEMENT) {
        accel_tap_service_subscribe(movement_handler);
        show_seconds_for_a_while(); // the user just looks at the watch
    }

    registered = true;
}

void unregister_tick_listener() {
    APP_LOG(APP_LOG_LEVEL_DEBUG, "unregistering tick listener");

    // Unregister from TickTimerService
    tick_timer_service_unsubscribe();
    accel_tap_service_unsubscribe();
    if (s_hide_seconds_timer) {
        app_timer_cancel(s_hide_seconds_timer);
        s_hide_seconds_timer = NULL;
    }
    s_shows_seconds = false;
    registered = false;
}

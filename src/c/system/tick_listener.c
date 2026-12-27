#include <pebble.h>
#include "tick_listener.h"
#include "../ui/layer/time.h"
#include "../ui/layer/date.h"
#include "../ui/layer/steps_or_heartrate.h"
#include "../ui/layer/weather_forecast.h"
#include "../weather/weather_data.h"
#include "../settings/clay_settings.h"

static bool registered = false;

// Method to react to tickHandler events (time changes)
static void tick_handler(tm *tick_time, TimeUnits units_changed) {
    (void) tick_time;
    APP_LOG(APP_LOG_LEVEL_DEBUG, "updating time & date");

    // The first tick after subscribing reports no changed units, even if the day changed in the meantime
    if (units_changed == 0 || (units_changed & DAY_UNIT)) {
        update_date();
    }

    update_time_layer();

    // With ShowSeconds this is called every second, but the weather only changes with the minute
    if (units_changed & MINUTE_UNIT) {
        weather_tick_update();
        weather_forecast_tick_update();
        update_steps_or_heartrate(); // there is no event for the end of an activity
    }
}

void register_tick_listener() {
    if (registered) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "ignoring register tick listener");
        return;
    }

    APP_LOG(APP_LOG_LEVEL_DEBUG, "registering tick listener");
    // Register with TickTimerService

    if (clay_get_settings()->ShowSeconds) {
        tick_timer_service_subscribe(SECOND_UNIT, tick_handler);
    } else {
        tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
    }

    registered = true;
}

void unregister_tick_listener() {
    APP_LOG(APP_LOG_LEVEL_DEBUG, "unregistering tick listener");

    // Unregister from TickTimerService
    tick_timer_service_unsubscribe();
    registered = false;
}

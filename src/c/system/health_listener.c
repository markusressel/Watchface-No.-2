#include <pebble.h>
#include "health_listener.h"
#include "../ui/layer/dot_ring.h"
#include "../ui/layer/stepcount.h"
#include "../ui/layer/heartrate.h"
#include "../ui/layer/steps_or_heartrate.h"
#include "../settings/persist_keys.h"
#include "../settings/clay_settings.h"

// Older readings say nothing about the current activity
#define HEARTRATE_MAX_AGE_SECONDS (5 * 60)

static bool registered = false;

static int s_heartrate_bpm = 0;
static time_t s_heartrate_time = 0; // when it was measured, 0 if that is unknown
static int s_step_count = 0;

int health_get_heartrate() {
    return s_heartrate_bpm;
}

int health_get_activity_heartrate() {
#if defined(PBL_HEALTH)
    const HealthActivityMask activities = HealthActivityWalk | HealthActivityRun | HealthActivityOpenWorkout;
    const bool is_recent = s_heartrate_time > 0 && time(NULL) - s_heartrate_time <= HEARTRATE_MAX_AGE_SECONDS;
    if (is_recent && (health_service_peek_current_activities() & activities)) {
        return s_heartrate_bpm;
    }
#endif
    return 0;
}

int health_get_step_count() {
    return s_step_count;
}

void health_refresh_step_count() {
    s_step_count = health_service_sum_today(HealthMetricStepCount);
    APP_LOG(APP_LOG_LEVEL_DEBUG, "stepcount: %d", s_step_count);
}

#if defined(PBL_HEALTH)
// Reads the current heart rate. The last one is kept if there is none.
static void refresh_heartrate() {
    const int heartrate = health_service_peek_current_value(HealthMetricHeartRateBPM);
    if (heartrate > 0) {
        s_heartrate_bpm = heartrate;
        s_heartrate_time = time(NULL);
    }
}

static void show_heartrate() {
    update_heartrate();
    update_steps_or_heartrate();
}

static void show_step_count() {
    update_stepcount();
    update_steps_or_heartrate();
    dot_ring_update();
}

static void health_handler(HealthEventType event, void *context) {
    // Which type of event occurred?
    switch (event) {
        case HealthEventSignificantUpdate:
            APP_LOG(APP_LOG_LEVEL_INFO, "New HealthService HealthEventSignificantUpdate event");
            refresh_heartrate();
            health_refresh_step_count();

            show_step_count();
            show_heartrate();
            break;
        case HealthEventMovementUpdate:
            APP_LOG(APP_LOG_LEVEL_INFO, "New HealthService HealthEventMovementUpdate event");

            health_refresh_step_count();

            show_step_count();
            break;
        case HealthEventSleepUpdate:
            APP_LOG(APP_LOG_LEVEL_INFO, "New HealthService HealthEventSleepUpdate event");
            break;
        case HealthEventHeartRateUpdate:
            APP_LOG(APP_LOG_LEVEL_INFO, "New HealthService HealthEventHeartRateUpdate event");
            refresh_heartrate();
            APP_LOG(APP_LOG_LEVEL_DEBUG, "heartrate: %d", s_heartrate_bpm);
            show_heartrate();
            break;
        case HealthEventMetricAlert:
            APP_LOG(APP_LOG_LEVEL_INFO, "New HealthService HealthEventMetricAlert event");
            health_refresh_step_count();

            show_step_count();
            break;
        default:
            APP_LOG(APP_LOG_LEVEL_INFO, "Ignoring unhandled event");
    }
}
#endif

static bool is_health_widget_active() {
#if defined(PBL_ROUND)
    if (clay_get_settings()->DotRing == DOT_RING_STEPS) {
        return true;
    }
#endif
    return clay_layout_contains(WIDGET_STEPCOUNT) || clay_layout_contains(WIDGET_HEARTRATE)
           || clay_layout_contains(WIDGET_STEPS_OR_HEARTRATE);
}

void register_health_event_listener() {
    if (registered) {
        return;
    }

#if defined(PBL_HEALTH)
    if (!is_health_widget_active()) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Health listener not registered: no health widget active");
        return;
    }

    // Attempt to subscribe 
    if (!health_service_events_subscribe(health_handler, NULL)) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to subscribe to health events!");
        return;
    }
    registered = true;
    APP_LOG(APP_LOG_LEVEL_DEBUG, "registering health listener");

    if (persist_exists(PERSIST_KEY_LAST_HEARTRATE)) {
        s_heartrate_bpm = persist_read_int(PERSIST_KEY_LAST_HEARTRATE);
    } else {
        s_heartrate_bpm = 0;
    }

    s_heartrate_time = 0;
    refresh_heartrate();
    health_refresh_step_count();
    APP_LOG(APP_LOG_LEVEL_DEBUG, "heartrate: %d", s_heartrate_bpm);

    // The layers were created before the values were loaded
    show_step_count();
    show_heartrate();
#else
    APP_LOG(APP_LOG_LEVEL_ERROR, "Health not available!");
#endif
}

void unregister_health_event_listener() {
    if (!registered) {
        return;
    }
    APP_LOG(APP_LOG_LEVEL_DEBUG, "unregistering health listener");

#if defined(PBL_HEALTH)
    health_service_events_unsubscribe();
    if (s_heartrate_bpm > 0) {
        persist_write_int(PERSIST_KEY_LAST_HEARTRATE, s_heartrate_bpm);
    }
#endif
    registered = false;
}

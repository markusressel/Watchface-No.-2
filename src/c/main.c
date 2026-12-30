#include "main.h"

#include "developer_options.h"

#include <pebble.h>
#include "ui/theme.h"
#include "settings/clay_settings.h"
#include "ui/watch_layout.h"
#include "app_messaging/app_messaging.h"
#include "ui/ui_state.h"
#include "system/backlight.h"
#include "weather/weather_data.h"
#include "ui/window.h"
#include "ui/launch_animation.h"

// Main Window
static Window *s_main_window;

Window *main_get_window() {
    return s_main_window;
}

// initializes the watchface
static void init() {
    APP_LOG(APP_LOG_LEVEL_DEBUG, "Developer Options: ShowLayerBounds=%d, IsEmulator=%d", DEV_OPTIONS.ShowLayerBounds, DEV_OPTIONS.IsEmulator);

    ClaySettings *settings = clay_load_settings();

    weather_init_data();

    // Create main Window element first
    s_main_window = window_create();

    // Initialize the UI state module
    ui_state_init(s_main_window);

    // Apply the theme and build the layout
    apply_theme_from_settings(settings, s_main_window);
    build_layout_from_settings(settings);

    // Set handler to manage the elements inside the Window
    window_set_window_handlers(
        s_main_window,
        (WindowHandlers){
            .load = window_load,
            .unload = window_unload
        }
    );

    // Show the Window on the watch, with animated=true
    window_stack_push(s_main_window, true);
    launch_animation_init(s_main_window);
}

// deinitializes the watchface
static void deinit() {
    backlight_keep_on(false);
    launch_animation_deinit();
    deinit_weather_data();

    ui_state_deinit();

    // Destroy Window
    window_destroy(s_main_window);
}

// watchface lifecycle
int main(void) {
    if (DEV_OPTIONS.IsEmulator) {
        // force backlight on continuously
        light_enable(true);
    }

    app_messaging_initialize();
    init();

    if (!clay_get_settings()->InitialSyncDone) {
        app_messaging_send_app_ready_and_request_settings();
    } else {
        app_messaging_send_app_ready();
    }

    app_event_loop();
    deinit();
}

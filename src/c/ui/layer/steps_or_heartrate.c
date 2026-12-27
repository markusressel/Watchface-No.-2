#include <pebble.h>

#include "steps_or_heartrate.h"

#include "../../settings/clay_settings.h"
#include "../../system/health_listener.h"
#include "../../ui/theme.h"
#include "dotted_text_layer.h"
#include "../../ui/layer_factory.h"
#include "../graphics/pixel_matrix_drawer.h"
#include "../ui_state.h"

static void update_layer(DottedTextLayer *layer) {
    char text[16];
    const Theme *theme = theme_get_theme();
    const int heartrate = health_get_activity_heartrate();
    if (heartrate > 0) {
        // The heart tells it apart from the steps, also without colors
        snprintf(text, sizeof(text), "%c%d", HEART_CHARACTER, heartrate);
        dotted_text_layer_set_color(layer, theme->HeartrateTextColor);
    } else {
        snprintf(text, sizeof(text), "%d", health_get_step_count());
        dotted_text_layer_set_color(layer, theme->StepcountTextColor);
    }
    dotted_text_layer_set_text(layer, text);
    dotted_text_layer_fit_width(layer);
}

void update_steps_or_heartrate() {
    ui_state_for_each_layer(WIDGET_STEPS_OR_HEARTRATE, update_layer);
}

Layer *create_steps_or_heartrate_layer(LayerBuilder builder) {
    const ClaySettings *settings = clay_get_settings();
    DottedTextLayer *layer = layer_factory_create_dotted_text_layer(
        builder,
        theme_get_theme()->StepcountTextColor,
        ROW_ALIGNMENT,
        VERTICAL_ALIGN_TOP,
        NULL
    );
    if (settings->DotAutoScale) {
        dotted_text_layer_set_auto_scale(layer, true);
    } else {
        dotted_text_layer_set_scale_factor(layer, settings->DotScaleFactor);
    }

    health_refresh_step_count();
    update_layer(layer);

    return layer;
}

void destroy_steps_or_heartrate_layer(Layer *layer) {
    dotted_text_layer_destroy(layer);
}

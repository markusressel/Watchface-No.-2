#include <pebble.h>

#include "heartrate.h"

#include "../../settings/clay_settings.h"
#include "../../system/health_listener.h"
#include "../../ui/theme.h"
#include "dotted_text_layer.h"
#include "../../ui/layer_factory.h"
#include "../ui_state.h"

static void update_heartrate_for_layer(DottedTextLayer *heartrate_layer) {
    static char s_buffer[16];

    const int heartrate = health_get_heartrate();
    if (heartrate <= 0) {
        snprintf(s_buffer, sizeof(s_buffer), "--");
    } else {
        snprintf(s_buffer, sizeof(s_buffer), "%d", heartrate);
    }

    dotted_text_layer_set_text(heartrate_layer, s_buffer);
    dotted_text_layer_fit_width(heartrate_layer);
}

void update_heartrate() {
    ui_state_for_each_layer(WIDGET_HEARTRATE, update_heartrate_for_layer);
}

Layer *create_heartrate_layer(LayerBuilder builder) {
    DottedTextLayer *heartrate_layer = layer_factory_create_dotted_text_layer(
        builder,
        theme_get_theme()->HeartrateTextColor,
        HORIZONTAL_ALIGN_RIGHT,
        VERTICAL_ALIGN_TOP,
        NULL
    );

    if (clay_get_settings()->DotAutoScale) {
        dotted_text_layer_set_auto_scale(heartrate_layer, true);
    } else {
        dotted_text_layer_set_scale_factor(heartrate_layer, clay_get_settings()->DotScaleFactor);
    }

    // The health listener owns the value: it restores the persisted one and updates this layer once it is registered
    update_heartrate_for_layer(heartrate_layer);

    return heartrate_layer;
}

void destroy_heartrate_layer(Layer *layer) {
    dotted_text_layer_destroy(layer);
}

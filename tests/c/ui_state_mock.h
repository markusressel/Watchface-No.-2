#pragma once

// Mock of ui_state.h for the tests of the widgets, showing the layers in s_mock_layers
#include "../../src/c/ui/ui_state.h"

static Layer *s_mock_layers[5];
static WidgetId s_mock_widgets[5];
static int s_row_count = 0;

void ui_state_for_each_layer(WidgetId widget, void (*callback)(Layer *layer)) {
    for (int i = 0; i < s_row_count; i++) {
        if (s_mock_widgets[i] == widget) {
            callback(s_mock_layers[i]);
        }
    }
}

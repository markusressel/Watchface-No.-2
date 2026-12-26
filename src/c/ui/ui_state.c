#include "ui_state.h"
#include "widget_table.h"
#include "layer/debug_layer.h"

#define MAX_ROW_LAYERS WATCH_LAYOUT_MAX_ROWS

typedef struct {
    Layer *layer;
    WidgetId widget_id;
} RowLayer;

static struct {
    Window *window;
    RowLayer row_layers[MAX_ROW_LAYERS];
    int row_count;
} s_ui_state;

void ui_state_init(Window *window) {
    s_ui_state.window = window;
    s_ui_state.row_count = 0;
    for (int i = 0; i < MAX_ROW_LAYERS; i++) {
        s_ui_state.row_layers[i].layer = NULL;
        s_ui_state.row_layers[i].widget_id = WIDGET_COUNT;
    }
}

void ui_state_deinit() {
    ui_state_destroy_layers();
}

void ui_state_create_layers(WatchLayout *layout) {
    s_ui_state.row_count = layout->row_count;
    Layer *window_layer = window_get_root_layer(s_ui_state.window);

    for (int i = 0; i < s_ui_state.row_count; i++) {
        LayerBuilder builder = watch_layout_make_builder(layout, window_layer, i);
        // Always valid, see clay_sanitize_settings()
        const WidgetId widget_id = layout->rows[i].widget;
        s_ui_state.row_layers[i].widget_id = widget_id;
        s_ui_state.row_layers[i].layer = WIDGET_TABLE[widget_id].create(builder);
    }
}

void ui_state_destroy_layers() {
    debug_layer_destroy_all_borders();

    for (int i = 0; i < s_ui_state.row_count; i++) {
        if (s_ui_state.row_layers[i].layer != NULL) {
            WIDGET_TABLE[s_ui_state.row_layers[i].widget_id].destroy(s_ui_state.row_layers[i].layer);
            s_ui_state.row_layers[i].layer = NULL;
            s_ui_state.row_layers[i].widget_id = WIDGET_COUNT;
        }
    }
    s_ui_state.row_count = 0;
}

void ui_state_for_each_layer(const WidgetId widget, void (*callback)(Layer *layer)) {
    for (int i = 0; i < s_ui_state.row_count; i++) {
        const RowLayer *row = &s_ui_state.row_layers[i];
        if (row->widget_id == widget && row->layer != NULL) {
            callback(row->layer);
        }
    }
}

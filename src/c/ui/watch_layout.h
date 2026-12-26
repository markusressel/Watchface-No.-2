#pragma once

#include <pebble.h>
#include "layer_factory.h"
#include "../ui/layer/widget.h"
#include "../settings/clay_settings.h"

// A single row in the layout.
typedef struct WatchRow {
    WidgetId widget;
} WatchRow;

// Minimum number of rows supported.
#define WATCH_LAYOUT_MIN_ROWS 5
// Maximum number of rows supported. The actual number may be lower based on hardware.
#define WATCH_LAYOUT_MAX_ROWS 7

// Full screen layout: an ordered list of rows from top to bottom.
// All rows are stacked from the top edge, and the remaining height is distributed
// evenly across the gaps between them. With auto scale the time row is higher than
// the others by ClaySettings.TimeRowRatio. To reorder, change the .rows array.
typedef struct WatchLayout {
    WatchRow rows[WATCH_LAYOUT_MAX_ROWS];
    int row_count;
} WatchLayout;

// Returns a LayerBuilder for row `row_index` in `layout`, sized and positioned
// according to built-in per-widget metrics and the scale settings.
LayerBuilder watch_layout_make_builder(
    const WatchLayout *layout,
    Layer *window_layer,
    int row_index
);

void build_layout_from_settings(ClaySettings *settings);

void main_reload_layout(ClaySettings *settings, Window *window);

WatchLayout *watch_layout_get_layout();

#pragma once

#include <pebble.h>
#include "layer_factory.h"
#include "../settings/widget_id.h"
#include "../settings/clay_settings.h"

// A single row in the layout.
typedef struct WatchRow {
    WidgetId widget;
} WatchRow;

// Full screen layout: an ordered list of rows from top to bottom.
// All rows are stacked from the top edge, and the remaining height is distributed
// across the gaps between them. The gaps next to the time are larger than the others,
// and all of them are larger than the gaps between the dots. With auto scale the time row
// is higher than the others by up to ClaySettings.TimeRowRatio. On round screens every row is centered and
// as wide as the circle allows. To reorder, change the .rows array.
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

// Space between the time and the line of the seconds. It is smaller than all gaps between rows, so that the line is seen
// as a part of the time.
#define SECONDS_LINE_GAP 2

// Height that the line of the seconds adds to the time row, including SECONDS_LINE_GAP. 0 if the
// seconds are turned off. The space is kept while they are hidden, so that the rows don't move.
int watch_layout_get_seconds_height();

// Height of all rows but the time in pixels, as of the last watch_layout_make_builder()
int watch_layout_get_standard_row_height();

void build_layout_from_settings(const ClaySettings *settings);

WatchLayout *watch_layout_get_layout();

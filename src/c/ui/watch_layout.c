#include "watch_layout.h"
#include "../settings/dot_rings.h"
#include "graphics/rim.h"
#include "widget_table.h"

// Layout is built at runtime from settings (see build_layout_from_settings).
static WatchLayout s_layout;

static int s_standard_row_height = 0;
static int s_seconds_height = 0;

#if defined(PBL_ROUND)
// The circle is too narrow for a row at the very top and bottom
#define EDGE_MARGIN (26 + inner_rings_width() * 2 / 3)
#define MIN_EDGE_MARGIN EDGE_MARGIN
// Space between the rows and the rim, used by the rings and the disconnect marker
#define RIM_MARGIN (8 + inner_rings_width())
#else
#define EDGE_MARGIN 5
#define MIN_EDGE_MARGIN 3 // if the rows need the space
#endif
#define ROW_GAP 1

// The gaps next to the time are 3/2 as large as the ones between the other rows
#define TIME_GAP_WEIGHT 3
#define STANDARD_GAP_WEIGHT 2
// Pixels that the gap between two rows should be larger than the gap between two dots, and at least has to be. The rows
// are hard to tell apart otherwise.
#define PREFERRED_EXTRA_GAP 2
#define MIN_EXTRA_GAP 1
// Part of its height that the forecast graph can lose. It has no dots, so it looks fine in any size.
#define GRAPH_SAVING_DIVISOR 5

#if defined(PBL_ROUND)
// Space that all rings but the one at the rim take
static int inner_rings_width() {
    const ClaySettings *settings = clay_get_settings();
    const int ring_count = dot_rings_count();
    const int dot_size = rim_dot_size(settings->DotWidth, settings->DotAutoScale, settings->DotScaleFactor);
    return ring_count > 1 ? (ring_count - 1) * rim_ring_distance(dot_size) : 0;
}

static int integer_sqrt(const int value) {
    int root = 0;
    while ((root + 1) * (root + 1) <= value) {
        root++;
    }
    return root;
}

// Returns the widest rectangle for a row that stays inside of the circle
static GRect row_bounds_in_circle(const GRect screen, const int y, const int height) {
    const int center = screen.size.w / 2;
    const int radius = center - RIM_MARGIN;
    // The edge of the row that is farther away from the center has less space
    const int distance_top = center - y;
    const int distance_bottom = y + height - center;
    const int distance = distance_top > distance_bottom ? distance_top : distance_bottom;
    const int half_width = distance < radius ? integer_sqrt(radius * radius - distance * distance) : 1;
    return GRect(center - half_width, y, 2 * half_width, height);
}
#endif

static int scaled_dimension(int value, float scale_factor) {
    int scaled = (int) (value * scale_factor + 0.5f);
    return scaled < 1 ? 1 : scaled;
}

static int pixel_row_height_for_scale(WidgetId widget, float scale_factor) {
    const ClaySettings *settings = clay_get_settings();
    int base_dot_height = settings->DotHeight;
    int base_gap_vertical = settings->DotVerticalGap;

    if (widget == WIDGET_TIME) {
        base_dot_height = 10;
        base_gap_vertical = 0;
    }

    int dot_height = scaled_dimension(base_dot_height, scale_factor);
    int gap_size_vertical = scaled_dimension(base_gap_vertical, scale_factor);
    return (5 * dot_height) + (4 * gap_size_vertical);
}

static bool has_seconds_line() {
    return clay_get_settings()->ShowSeconds != SECONDS_OFF && !dot_rings_contain(DOT_RING_SECONDS);
}

// The dots of the line have the height of those in the standard rows
static void set_seconds_height(const bool show_seconds, const int dot_height) {
    s_seconds_height = show_seconds ? SECONDS_LINE_GAP + dot_height : 0;
}

static int layout_row_gap_count(const WatchLayout *layout) {
    return layout->row_count > 1 ? layout->row_count - 1 : 0;
}

// Heights of the rows and the gaps between them in pixels
typedef struct RowMetrics {
    int heights[WATCH_LAYOUT_MAX_ROWS];
    int top; // y position of the first row
    int time_gap; // between the time and another row
    int standard_gap; // between all other rows
} RowMetrics;

// Checks if the time is above or below the gap after a row
static bool is_time_gap(const WatchLayout *layout, const int row_index) {
    return layout->rows[row_index].widget == WIDGET_TIME || layout->rows[row_index + 1].widget == WIDGET_TIME;
}

static int count_time_gaps(const WatchLayout *layout) {
    int count = 0;
    for (int i = 0; i < layout_row_gap_count(layout); i++) {
        if (is_time_gap(layout, i)) count++;
    }
    return count;
}

static int count_rows_with(const WatchLayout *layout, const WidgetId widget) {
    int count = 0;
    for (int i = 0; i < layout->row_count; i++) {
        if (layout->rows[i].widget == widget) count++;
    }
    return count;
}

static int sum_of_heights(const WatchLayout *layout, const RowMetrics *metrics) {
    int sum = 0;
    for (int i = 0; i < layout->row_count; i++) {
        sum += metrics->heights[i];
    }
    return sum;
}

// Distributes the free height across the gaps. All gaps of the same kind are equal, the pixels that are left are split
// between the top and the bottom.
static void distribute_gaps(
    const WatchLayout *layout, const int screen_height, const int edge_margin, const int min_standard_gap,
    RowMetrics *metrics
) {
    const int time_gaps = count_time_gaps(layout);
    const int standard_gaps = layout_row_gap_count(layout) - time_gaps;
    int space = screen_height - 2 * edge_margin - sum_of_heights(layout, metrics);
    if (space < 0) space = 0;

    const int weight = STANDARD_GAP_WEIGHT * standard_gaps + TIME_GAP_WEIGHT * time_gaps;
    metrics->standard_gap = weight > 0 ? STANDARD_GAP_WEIGHT * space / weight : 0;
    if (metrics->standard_gap < min_standard_gap) metrics->standard_gap = min_standard_gap;
    space -= standard_gaps * metrics->standard_gap;
    metrics->time_gap = time_gaps > 0 && space > 0 ? space / time_gaps : 0;
    space -= time_gaps * metrics->time_gap;
    metrics->top = edge_margin + (space > 0 ? space / 2 : 0);
}

// Returns the largest height of a row with whole dots and gaps that fits the budget
static int standard_height_for_budget(const float budget, int *dot_gap) {
    const ClaySettings *settings = clay_get_settings();
    const int base_height = 5 * settings->DotHeight + 4 * settings->DotVerticalGap;
    float scale = budget / (float) base_height;
    int height = 0;
    *dot_gap = 0;
    // The second attempt accounts for the rounding of all 9 dots and gaps
    for (int attempt = 0; attempt < 2; attempt++) {
        if (scale <= 0.0f) scale = 0.1f;
        *dot_gap = (int) ((float) settings->DotVerticalGap * scale + 0.5f);
        height = 5 * (int) ((float) settings->DotHeight * scale + 0.5f) + 4 * *dot_gap;
        if (height <= (int) budget || budget <= 4.5f) break;
        scale = (budget - 4.5f) / (float) base_height;
    }
    return height < 1 ? 1 : height;
}

// Makes the outer margin and the forecast graphs smaller to get the missing pixels. Returns false if that isn't enough.
static bool save_height(const WatchLayout *layout, int missing, int *edge_margin, RowMetrics *metrics) {
    while (missing > 0 && *edge_margin > MIN_EDGE_MARGIN) {
        (*edge_margin)--;
        missing -= 2;
    }
    const int graph_count = count_rows_with(layout, WIDGET_WEATHER_FORECAST);
    if (missing <= 0) return true;
    if (graph_count == 0) return false;

    const int saving = (missing + graph_count - 1) / graph_count;
    if (saving > s_standard_row_height / GRAPH_SAVING_DIVISOR) return false;
    for (int i = 0; i < layout->row_count; i++) {
        if (layout->rows[i].widget == WIDGET_WEATHER_FORECAST) metrics->heights[i] -= saving;
    }
    return true;
}

static void set_heights(const WatchLayout *layout, const int time_height, RowMetrics *metrics) {
    bool has_time = false;
    for (int i = 0; i < layout->row_count; i++) {
        const bool is_time = !has_time && layout->rows[i].widget == WIDGET_TIME;
        metrics->heights[i] = is_time ? time_height : s_standard_row_height;
        if (layout->rows[i].widget == WIDGET_TIME) metrics->heights[i] += s_seconds_height;
        has_time = has_time || is_time;
    }
}

static void limit_graph_height(const WatchLayout *layout, const int max_height, RowMetrics *metrics) {
    for (int i = 0; i < layout->row_count; i++) {
        if (layout->rows[i].widget == WIDGET_WEATHER_FORECAST && metrics->heights[i] > max_height) {
            metrics->heights[i] = max_height;
        }
    }
}

// Finds the largest rows with whole dots that leave enough space between them. If there isn't enough, the outer margin
// and the graph get smaller first, then the time, and then all rows.
static void fit_auto_rows(
    const WatchLayout *layout, const int screen_height, const bool show_seconds, const int max_graph_height,
    RowMetrics *metrics
) {
    const ClaySettings *settings = clay_get_settings();
    const float time_ratio = settings->TimeRowRatio > 0.01f ? settings->TimeRowRatio : 1.2f;
    const int gap_count = layout_row_gap_count(layout);
    const int time_gaps = count_time_gaps(layout);
    const bool has_time = count_rows_with(layout, WIDGET_TIME) > 0;
    const int standard_rows = layout->row_count - (has_time ? 1 : 0);

    int available = screen_height - 2 * EDGE_MARGIN - gap_count * ROW_GAP;
    if (available < layout->row_count) available = layout->row_count;
    const float max_budget = (float) available / ((float) standard_rows + (has_time ? time_ratio : 0.0f));

    for (float budget = max_budget; ; budget -= 1.0f) {
        int dot_gap;
        s_standard_row_height = standard_height_for_budget(budget, &dot_gap);
        set_seconds_height(show_seconds, (s_standard_row_height - 4 * dot_gap) / 5);

        // The time has no gaps between its dots, so whole dots need a multiple of their number
        int max_time_height = (int) (max_budget * time_ratio + 0.5f) / 5 * 5;
        int min_time_height = (s_standard_row_height + 4) / 5 * 5;
        if (max_time_height < 5) max_time_height = 5;
        if (min_time_height > max_time_height) min_time_height = max_time_height;

        for (int time_height = max_time_height; time_height >= min_time_height; time_height -= 5) {
            for (int extra_gap = PREFERRED_EXTRA_GAP; extra_gap >= MIN_EXTRA_GAP; extra_gap--) {
                const int min_gap = dot_gap + extra_gap;
                const int required = gap_count * min_gap + time_gaps; // one more pixel next to the time
                int edge_margin = EDGE_MARGIN;
                set_heights(layout, time_height, metrics);
                const int space = screen_height - 2 * edge_margin - sum_of_heights(layout, metrics);
                if (save_height(layout, required - space, &edge_margin, metrics)) {
                    limit_graph_height(layout, max_graph_height, metrics);
                    distribute_gaps(layout, screen_height, edge_margin, min_gap, metrics);
                    return;
                }
            }
        }
        if (budget <= 6.0f) break;
    }

    // Not enough space for these gaps, even with the smallest rows
    distribute_gaps(layout, screen_height, MIN_EDGE_MARGIN, 0, metrics);
}

static void compute_auto_rows(const WatchLayout *layout, const int screen_height, RowMetrics *metrics) {
    fit_auto_rows(layout, screen_height, false, screen_height, metrics);
    if (!has_seconds_line()) return;

    // The time can get smaller to make space for the line of the seconds. The graph would use what is left of that, but
    // it should not change with the seconds, so the gaps get it.
    int graph_height = screen_height;
    for (int i = 0; i < layout->row_count; i++) {
        if (layout->rows[i].widget == WIDGET_WEATHER_FORECAST) graph_height = metrics->heights[i];
    }
    fit_auto_rows(layout, screen_height, true, graph_height, metrics);
}

static void compute_manual_rows(const WatchLayout *layout, const int screen_height, RowMetrics *metrics) {
    const ClaySettings *settings = clay_get_settings();
    const float pixel_scale = settings->DotScaleFactor > 0.0f ? settings->DotScaleFactor : 1.0f;
    set_seconds_height(has_seconds_line(), scaled_dimension(settings->DotHeight, pixel_scale));
    for (int i = 0; i < layout->row_count; i++) {
        metrics->heights[i] = pixel_row_height_for_scale(layout->rows[i].widget, pixel_scale);
        if (layout->rows[i].widget == WIDGET_TIME) metrics->heights[i] += s_seconds_height;
    }
    s_standard_row_height = pixel_row_height_for_scale(WIDGET_DATE, pixel_scale);
    distribute_gaps(layout, screen_height, EDGE_MARGIN, ROW_GAP, metrics);
}

LayerBuilder watch_layout_make_builder(
    const WatchLayout *layout,
    Layer *window_layer,
    int row_index
) {
    const GRect screen = layer_get_bounds(window_layer);

    RowMetrics metrics;
    if (clay_get_settings()->DotAutoScale) {
        compute_auto_rows(layout, screen.size.h, &metrics);
    } else {
        compute_manual_rows(layout, screen.size.h, &metrics);
    }

    int y = metrics.top;
    for (int i = 0; i < row_index; i++) {
        y += metrics.heights[i] + (is_time_gap(layout, i) ? metrics.time_gap : metrics.standard_gap);
    }

#if defined(PBL_ROUND)
    GRect bounds = row_bounds_in_circle(screen, y, metrics.heights[row_index]);
#else
    const WidgetDescriptor *widget = &WIDGET_TABLE[layout->rows[row_index].widget];
    GRect bounds = GRect(widget->x, y, screen.size.w - widget->width_margin, metrics.heights[row_index]);
#endif
    // APP_LOG(APP_LOG_LEVEL_DEBUG, "watch_layout: building row %d, widget %d, bounds=(%d,%d,%d,%d)", row_index, layout->rows[row_index].widget, bounds.origin.x, bounds.origin.y, bounds.size.w, bounds.size.h);
    return layer_builder_from_rect(window_layer, bounds);
}

int watch_layout_get_seconds_height() {
    return s_seconds_height;
}

int watch_layout_get_standard_row_height() {
    return s_standard_row_height;
}

void build_layout_from_settings(const ClaySettings *settings) {
    APP_LOG(APP_LOG_LEVEL_DEBUG, "build_layout_from_settings");

    int row_count = settings->LayoutRowCount;
    if (row_count < WATCH_LAYOUT_MIN_ROWS) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Layout row count too low, setting to minimum of %d", WATCH_LAYOUT_MIN_ROWS);
        row_count = WATCH_LAYOUT_MIN_ROWS;
    } else if (row_count > WATCH_LAYOUT_MAX_ROWS) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Layout row count too high, setting to maximum of %d", WATCH_LAYOUT_MAX_ROWS);
        row_count = WATCH_LAYOUT_MAX_ROWS;
    }

    s_layout.row_count = row_count;
    for (int i = 0; i < WATCH_LAYOUT_MAX_ROWS; i++) {
        s_layout.rows[i].widget = (WidgetId) settings->RowWidgets[i];
    }
}

WatchLayout *watch_layout_get_layout() {
    return &s_layout;
}

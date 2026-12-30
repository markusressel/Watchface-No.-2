#include "launch_animation.h"

#include "theme.h"
#include "../settings/clay_settings.h"

#define DURATION_MS 450
#define MIN_LIGHT_RADIUS 14

static Window *s_window = NULL;
static Animation *s_animation = NULL; // NULL if it isn't running
static int s_elapsed_ms = 0;

static void redraw() {
    if (s_window) layer_mark_dirty(window_get_root_layer(s_window));
}

static void update(Animation *animation, const AnimationProgress progress) {
    s_elapsed_ms = (int) (progress * DURATION_MS / ANIMATION_NORMALIZED_MAX);
    redraw();
}

static void teardown(Animation *animation) {
    s_animation = NULL;
    redraw();
}

static const AnimationImplementation IMPLEMENTATION = {.update = update, .teardown = teardown};

// The watchface is completely visible or covered
static void did_focus_handler(const bool in_focus) {
    if (!in_focus || s_animation) {
        return;
    }
    const BatteryChargeState battery = battery_state_service_peek();
    if (!battery.is_charging && battery.charge_percent <= clay_get_settings()->LowBatteryThreshold) {
        return;
    }
    s_elapsed_ms = 0;
    s_animation = animation_create();
    animation_set_duration(s_animation, DURATION_MS);
    animation_set_curve(s_animation, AnimationCurveLinear);
    animation_set_implementation(s_animation, &IMPLEMENTATION);
    animation_schedule(s_animation);
}

void launch_animation_init(Window *window) {
    s_window = window;
    app_focus_service_subscribe_handlers((AppFocusHandlers) {.did_focus = did_focus_handler});
}

void launch_animation_deinit() {
    app_focus_service_unsubscribe();
    s_window = NULL;
    if (s_animation) {
        animation_unschedule(s_animation);
    }
}

// --- Glow ---

static int light_radius(const int length) {
    return length / 4 > MIN_LIGHT_RADIUS ? length / 4 : MIN_LIGHT_RADIUS;
}

int launch_animation_glow_level(const int position, const int length) {
    if (!s_animation) {
        return 0;
    }
    // The light comes from outside and leaves again
    const int radius = light_radius(length);
    const int center = (length + 2 * radius) * s_elapsed_ms / DURATION_MS - radius;
    const int distance = abs(position - center);
    return distance >= radius ? 0 : distance >= radius / 2 ? 1 : 2;
}

#if defined(PBL_COLOR)
GColor launch_animation_glow_color(const GColor color, const int level) {
    const GColor background = theme_get_theme()->BackgroundColor;
    return (GColor) {
        .a = 3,
        .r = (color.r * level + background.r * (3 - level) + 1) / 3,
        .g = (color.g * level + background.g * (3 - level) + 1) / 3,
        .b = (color.b * level + background.b * (3 - level) + 1) / 3,
    };
}
#endif

// A pixel is the value of its color, or 0 and 1 on black and white screens
static uint8_t get_pixel(const GBitmapDataRowInfo *row, const int x) {
#if defined(PBL_COLOR)
    return row->data[x];
#else
    return (row->data[x / 8] >> (x % 8)) & 1;
#endif
}

static void set_glow(const GBitmapDataRowInfo *row, const int x, const int y, const uint8_t neighbor, const int level) {
#if defined(PBL_COLOR)
    row->data[x] = launch_animation_glow_color((GColor) {.argb = neighbor}, level).argb;
#else
    if (level < 2 && (x + y) % 2 == 0) {
        return; // every other pixel looks like a weaker light
    }
    row->data[x / 8] ^= 1 << (x % 8);
#endif
}

// Copies the pixels of a row in the given columns. Columns outside of the screen are background.
static void read_row(const GBitmap *frame, const int y, const int left, const int width, const uint8_t background, uint8_t *pixels) {
    memset(pixels, background, width);
    if (y < 0 || y >= gbitmap_get_bounds(frame).size.h) {
        return;
    }
    const GBitmapDataRowInfo row = gbitmap_get_data_row_info(frame, y);
    for (int i = 0; i < width; i++) {
        const int x = left + i;
        if (x >= row.min_x && x <= row.max_x) pixels[i] = get_pixel(&row, x);
    }
}

// The background pixels next to a dot get the color of its glow
static void draw_glow(const GBitmap *frame, const GRect area, const bool to_left, const uint8_t background, uint8_t *buffer) {
    // The glow reaches a pixel beyond the area, but nothing outside of the area glows
    const int width = area.size.w + 2;
    const int left = area.origin.x - 1;
    uint8_t *above = buffer;
    uint8_t *current = buffer + width;
    uint8_t *below = buffer + 2 * width;
    memset(buffer, background, 2 * width);

    for (int i = -1; i <= area.size.h; i++) {
        const int y = area.origin.y + i;
        if (i + 1 < area.size.h) {
            read_row(frame, y + 1, left, width, background, below);
            below[0] = below[width - 1] = background;
        } else {
            memset(below, background, width);
        }
        if (y >= 0 && y < gbitmap_get_bounds(frame).size.h) {
            const GBitmapDataRowInfo row = gbitmap_get_data_row_info(frame, y);
            for (int column = 0; column < width; column++) {
                const int x = left + column;
                const int position = to_left ? width - 1 - column : column;
                const int level = launch_animation_glow_level(position, width);
                if (level == 0 || x < row.min_x || x > row.max_x || get_pixel(&row, x) != background) {
                    continue;
                }
                uint8_t neighbor = background;
                if (column > 0) neighbor = current[column - 1];
                if (neighbor == background && column < width - 1) neighbor = current[column + 1];
                if (neighbor == background) neighbor = above[column];
                if (neighbor == background) neighbor = below[column];
                if (neighbor != background) set_glow(&row, x, y, neighbor, level);
            }
        }
        uint8_t *next = above;
        above = current;
        current = below;
        below = next;
    }
}

void launch_animation_draw_glow(GContext *ctx, const Layer *layer, const GRect area, const bool to_left) {
    if (!s_animation || area.size.w <= 0 || area.size.h <= 0) {
        return;
    }
    // Three rows, too large for the stack
    uint8_t *buffer = malloc(3 * (area.size.w + 2));
    if (!buffer) {
        APP_LOG(APP_LOG_LEVEL_WARNING, "Not enough memory for the glow");
        return;
    }
    GBitmap *frame = graphics_capture_frame_buffer(ctx);
    if (frame) {
        const GColor background = theme_get_theme()->BackgroundColor;
#if defined(PBL_COLOR)
        const uint8_t background_pixel = background.argb;
#else
        const uint8_t background_pixel = gcolor_equal(background, GColorWhite);
#endif
        draw_glow(frame, layer_convert_rect_to_screen(layer, area), to_left, background_pixel, buffer);
        graphics_release_frame_buffer(ctx, frame);
    }
    free(buffer);
}

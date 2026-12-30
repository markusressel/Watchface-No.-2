#include "time_font.h"
#include "time_font_sizes.h"

static int character_gap(const TimeFontSize *size) {
    return (size->digit_height + 4) / 9;
}

static int character_width(const TimeFontSize *size, const char character) {
    return character == ':' ? size->colon_width : size->digit_width;
}

int time_font_text_width(const TimeFontSize *size, const char *text) {
    int width = 0;
    for (const char *character = text; *character; character++) {
        if (character != text) width += character_gap(size);
        width += character_width(size, *character);
    }
    return width;
}

int time_font_centered_y(const int row_height, const int digit_height) {
    const int free_height = row_height - digit_height;
    return free_height > 0 ? (free_height + 1) / 2 : free_height / 2;
}

GFont time_font_load(const TimeFontSize *size) {
    return size->is_system_font
        ? fonts_get_system_font(size->system_font)
        : fonts_load_custom_font(resource_get_handle(size->resource_id));
}

void time_font_unload(const TimeFontSize *size, const GFont font) {
    if (!size->is_system_font) {
        fonts_unload_custom_font(font);
    }
}

const TimeFontSize *time_font_find_size(const TimeFont font, const char *text, const GSize available) {
    const TimeFontSize *largest = NULL;
    for (size_t i = 0; i < ARRAY_LENGTH(TIME_FONT_SIZES); i++) {
        const TimeFontSize *size = &TIME_FONT_SIZES[i];
        const int max_height = available.h + (size->is_system_font ? SYSTEM_FONT_EXTRA_HEIGHT : 0);
        if (size->font == font && size->digit_height <= max_height
            && time_font_text_width(size, text) <= available.w) {
            largest = size; // they are sorted
        }
    }
    return largest;
}

void time_font_draw(
    GContext *ctx, const TimeFontSize *size, const GFont font, const char *text, const GPoint position,
    const GColor color
) {
    graphics_context_set_text_color(ctx, color);
    int x = position.x;
    // One by one, because the colon of a font with equal widths would take as much space as a digit
    for (const char *character = text; *character; character++) {
        const char single[] = {*character, '\0'};
        const int left = *character == ':' ? size->colon_left : size->digit_left;
        // Large enough for the empty space around the digits too, otherwise the watch doesn't draw them
        const GRect box = GRect(x - left, position.y - size->digit_top, 2 * size->digit_height, 2 * size->digit_height);
        graphics_draw_text(ctx, single, font, box, GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
        x += character_width(size, *character) + character_gap(size);
    }
}

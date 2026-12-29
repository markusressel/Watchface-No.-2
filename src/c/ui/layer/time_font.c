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

const TimeFontSize *time_font_find_size(const TimeFont font, const char *text, const GSize available) {
    const TimeFontSize *largest = NULL;
    for (size_t i = 0; i < ARRAY_LENGTH(TIME_FONT_SIZES); i++) {
        const TimeFontSize *size = &TIME_FONT_SIZES[i];
        if (size->font == font && size->digit_height <= available.h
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

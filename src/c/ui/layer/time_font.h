#pragma once

#include <pebble.h>
#include "../../settings/clay_settings.h"

// Draws the time with a font instead of dots. The height of the row never depends on the font: the largest size whose
// digits fit is used, without the empty space that a font has above and below them.

// A font resource, and the pixels its digits cover. All digits get the same width, so that the time doesn't move.
typedef struct TimeFontSize {
    union {
        uint32_t resource_id;
        const char *system_font; // FONT_KEY_... if is_system_font is set
    };
    bool is_system_font;
    uint8_t font; // TimeFont
    int8_t digit_top; // empty space above the digits
    uint8_t digit_height;
    int8_t digit_left; // empty space to the left of the widest digit
    uint8_t digit_width;
    int8_t colon_left;
    uint8_t colon_width;
} TimeFontSize;

// The fonts of the firmware only exist in a few sizes. Their digits may be this much higher than the row, which is less
// than the gaps next to it.
#define SYSTEM_FONT_EXTRA_HEIGHT 2

// Returns the y position of digits that are centered in a row
int time_font_centered_y(int row_height, int digit_height);

// Returns the font of a size, or NULL if it can't be loaded
GFont time_font_load(const TimeFontSize *size);

void time_font_unload(const TimeFontSize *size, GFont font);

// Returns the largest size in which the text fits, or NULL
const TimeFontSize *time_font_find_size(TimeFont font, const char *text, GSize available);

int time_font_text_width(const TimeFontSize *size, const char *text);

// Draws the text with the top left corner of its digits at the position
void time_font_draw(
    GContext *ctx, const TimeFontSize *size, GFont font, const char *text, GPoint position, GColor color
);

#pragma once

#include <pebble.h>
#include "../../settings/clay_settings.h"

// Draws the time with a font instead of dots. The height of the row never depends on the font: the largest size whose
// digits fit is used, without the empty space that a font has above and below them.

// A font resource, and the pixels its digits cover. All digits get the same width, so that the time doesn't move.
typedef struct TimeFontSize {
    uint32_t resource_id;
    uint8_t font; // TimeFont
    int8_t digit_top; // empty space above the digits
    uint8_t digit_height;
    int8_t digit_left; // empty space to the left of the widest digit
    uint8_t digit_width;
    int8_t colon_left;
    uint8_t colon_width;
} TimeFontSize;

// Returns the largest size in which the text fits, or NULL
const TimeFontSize *time_font_find_size(TimeFont font, const char *text, GSize available);

int time_font_text_width(const TimeFontSize *size, const char *text);

// Draws the text with the top left corner of its digits at the position
void time_font_draw(
    GContext *ctx, const TimeFontSize *size, GFont font, const char *text, GPoint position, GColor color
);

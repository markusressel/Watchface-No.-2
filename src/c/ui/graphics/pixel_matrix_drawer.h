#pragma once
#include <pebble.h>

#include "dot_metrics.h"

// Draws a heart, instead of a control character
#define HEART_CHARACTER '\x03'

// Draws a character onto the canvas at the specified position. The dots and gaps are rounded to whole pixels.
//
// @param ctx                  Pebble graphics context
// @param point_zero           start coordinate, where matrix[0][0] will be drawn
// @param character            The character to draw
// @param color                The color to draw the character in
// @param dot_width            The width of a single dot
// @param dot_height           The height of a single dot
// @param gap_size_horizontal  The size of horizontally empty space between two dots
// @param gap_size_vertical    The size of vertically empty space between two dots
// @param align_right          Draws the characters from right to left instead of left to right
// @param digit_size           Size variant for digits
// @return  width of the drawn character in pixels
int pixel_matrix_drawer_draw_char(
    GContext *ctx,
    float start_x, float start_y,
    char character,
    GColor color,
    float dot_width, float dot_height,
    float gap_size_horizontal, float gap_size_vertical,
    bool align_right,
    int digit_size);

// Returns the width of a character in pixels, as pixel_matrix_drawer_draw_char() draws it. Not all characters use the
// grid of the dots: the "/" is a straight line of dots.
int pixel_matrix_drawer_char_pixel_width(char character, int digit_size, int dot_width, int gap_horizontal);

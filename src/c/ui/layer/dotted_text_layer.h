#pragma once
#include <pebble.h>
#include "../graphics/dot_metrics.h"

// A text layer that renders characters individually using the pebble graphics api
// in a dotted style
typedef Layer DottedTextLayer;

typedef enum DottedTextOffsetUnit {
    DOTTED_TEXT_OFFSET_UNIT_PIXELS = 0,
    DOTTED_TEXT_OFFSET_UNIT_BLOCKS = 1,
} DottedTextOffsetUnit;

typedef enum HorizontalAlignment {
    HORIZONTAL_ALIGN_LEFT = 0,
    HORIZONTAL_ALIGN_CENTER = 1,
    HORIZONTAL_ALIGN_RIGHT = 2,
} HorizontalAlignment;

// Alignment of the content of a row: centered on round screens, at the right edge on all others
#if defined(PBL_ROUND)
#define ROW_ALIGNMENT HORIZONTAL_ALIGN_CENTER
#else
#define ROW_ALIGNMENT HORIZONTAL_ALIGN_RIGHT
#endif

// Returns the x position of content in a row, see ROW_ALIGNMENT
static inline int row_content_x(const int row_width, const int content_width) {
    const int free_width = row_width - content_width;
    return ROW_ALIGNMENT == HORIZONTAL_ALIGN_CENTER ? free_width / 2 : free_width;
}

typedef enum VerticalAlignment {
    VERTICAL_ALIGN_TOP = 0,
    VERTICAL_ALIGN_CENTER = 1,
    VERTICAL_ALIGN_BOTTOM = 2,
} VerticalAlignment;

typedef struct DottedTextLayerData {
    char *text;
    float scale_factor;
    float fit_scale; // Scale that makes the text fit the width, 0 if it fits anyway
    uint8_t fit_gap; // Horizontal gap that makes the text fit the width, only used with fit_scale
    uint8_t fit_character_offset; // The same for the space between the characters
    GColor text_color;
    int16_t character_offset_value;
    int8_t custom_dot_width;
    int8_t custom_dot_height;
    int8_t custom_gap_horizontal;
    int8_t custom_gap_vertical;
    uint8_t horizontal_alignment: 2;
    uint8_t vertical_alignment: 2;
    uint8_t character_offset_unit: 1;
    bool character_offset_overridden: 1;
    bool auto_scale: 1;
    bool use_custom_metrics: 1;
    bool equal_digit_widths: 1;
} __attribute__((__packed__)) DottedTextLayerData;


// Use this method to create a DottedTextLayer
//
// @param bounds  The boundaries for the created layer
DottedTextLayer *dotted_text_layer_create(GRect bounds);


// Use this method to set the text for the layer
// 
// Keep in mind that this layer only supports a small subset of all characters
// and they are drawn manually using graphics api, not like a font.
//
// @param dotted_text_layer  the layer you want to set the text to
// @param text               the text to set
void dotted_text_layer_set_text(DottedTextLayer *dotted_text_layer, const char *text);


// Use this method to set the text color for the layer
// 
// @param dotted_text_layer  the layer you want to set the color to
// @param color              the color to set
void dotted_text_layer_set_color(DottedTextLayer *dotted_text_layer, GColor color);

void dotted_text_layer_set_horizontal_alignment(
    DottedTextLayer *dotted_text_layer,
    HorizontalAlignment alignment
);
void dotted_text_layer_set_vertical_alignment(
    DottedTextLayer *dotted_text_layer,
    VerticalAlignment alignment
);

// Use this method to set the scale factor for the layer.
// This scales dot size, dot gaps, and spacing between characters.
//
// @param dotted_text_layer  the layer you want to set the color to
// @param scale_factor       the scale factor to set (> 0.0f)
void dotted_text_layer_set_scale_factor(DottedTextLayer *dotted_text_layer, float scale_factor);

// Override spacing between adjacent characters.
// unit:
// - DOTTED_TEXT_OFFSET_UNIT_PIXELS: value is interpreted as pixels before scaling
// - DOTTED_TEXT_OFFSET_UNIT_BLOCKS: value is interpreted as block-count * dot-width
void dotted_text_layer_set_character_offset(
    DottedTextLayer *dotted_text_layer,
    int value,
    DottedTextOffsetUnit unit
);

// Enable/disable automatic scale fitting to the layer height.
// When enabled, scale is computed from available vertical space.
void dotted_text_layer_set_auto_scale(DottedTextLayer *dotted_text_layer, bool enabled);

// Override matrix metrics (base values before scaling) for this layer only.
void dotted_text_layer_set_custom_metrics(
    DottedTextLayer *dotted_text_layer,
    int dot_width,
    int dot_height,
    int gap_horizontal,
    int gap_vertical
);

// Gives the narrow "1" as much space as the other digits, so that the text doesn't move when its digits change.
void dotted_text_layer_set_equal_digit_widths(DottedTextLayer *dotted_text_layer, bool enabled);

// Calculate the total width of the current text content in pixels,
// considering current scale and metrics.
int dotted_text_layer_get_content_width(DottedTextLayer *dotted_text_layer);


// Returns the width of a dot in pixels as it is drawn.
float dotted_text_layer_get_dot_width(const DottedTextLayer *dotted_text_layer);

// Returns the space between two characters in pixels as it is drawn.
int dotted_text_layer_get_character_offset(const DottedTextLayer *dotted_text_layer);

// Makes the text fit into the width of its layer: narrows the space between the characters first, then the gaps between
// the dots, and then shrinks everything.
// Text that already fits keeps its size. Call it again after changing the text or the metrics.
//
// @return false if the text is too wide even for the smallest size
bool dotted_text_layer_fit_width(DottedTextLayer *dotted_text_layer);

// Like dotted_text_layer_fit_width(), for several layers that share a row and need the same dot size.
// Doesn't redraw the layers, so it can be used in an update function of their parent.
//
// @param layers           The layers, NULL entries are ignored. The first one determines the scale.
// @param layer_count      Number of layers
// @param available_width  Width of the row in pixels
// @param get_width        Returns the current width of all layers, including the space between them
// @param context          Passed to get_width
bool dotted_text_layers_fit_width(
    DottedTextLayer *const layers[],
    int layer_count,
    int available_width,
    int (*get_width)(void *context),
    void *context
);


// Use this method to destroy a DottedTextLayer
//
// @param dotted_text_layer  The layer to destroy
void dotted_text_layer_destroy(DottedTextLayer *dotted_text_layer);

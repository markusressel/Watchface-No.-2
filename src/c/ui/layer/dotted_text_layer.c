#include "dotted_text_layer.h"

#include "../graphics/dot_metrics.h"
#include "../graphics/pixel_matrix_drawer.h"
#include "../../settings/clay_settings.h"

// Text that is too wide is drawn smaller, down to this scale
#define FIT_SCALE_STEP 0.1f
#define FIT_SCALE_MIN (0.3f - FIT_SCALE_STEP / 2) // half a step less, as the steps don't add up exactly

static DottedTextLayerData *get_layer_data(const DottedTextLayer *dotted_text_layer) {
    return layer_get_data(dotted_text_layer);
}

// Everything needed to lay out the text of a layer
typedef struct TextMetrics {
    DotMetrics dots;
    int digit_width;
    float character_offset;
    float text_width;
} TextMetrics;

// Returns the dot size and gaps that the layer is drawn with
static DotMetrics scale_dots(const DottedTextLayerData *data, const int available_height) {
    DotBaseMetrics base = dot_metrics_base_from_settings(clay_get_settings());
    if (data->use_custom_metrics) {
        base = (DotBaseMetrics){
            .dot_width = data->custom_dot_width,
            .dot_height = data->custom_dot_height,
            .gap_horizontal = data->custom_gap_horizontal,
            .gap_vertical = data->custom_gap_vertical,
        };
    }

    const bool is_fitted = data->fit_scale > 0.0f;
    DotMetrics dots = dot_metrics_scale(
        base,
        data->auto_scale && !is_fitted,
        is_fitted ? data->fit_scale : data->scale_factor,
        available_height
    );
    if (is_fitted && dots.gap_horizontal > (float) data->fit_gap) {
        dots.gap_horizontal = (float) data->fit_gap;
    }
    return dots;
}

// Smallest space between two characters that still tells them apart
static int narrowest_character_offset(const DottedTextLayerData *data, const DotMetrics *dots) {
    const int dot_width = (int) dots->dot_width;
    if (data->character_offset_overridden) {
        return (dot_width + 1) / 2;
    }
    // It has to be wider than the gap between the dots of a character
    return (int) dots->gap_horizontal + (dot_width + 2) / 3;
}

// Space that a character takes, which can be wider than its dots
static int character_cell_width(
    const DottedTextLayerData *data, const char character, const int digit_width, const DotMetrics *dots
) {
    const bool is_digit = character >= '0' && character <= '9';
    return pixel_matrix_drawer_char_pixel_width(
        data->equal_digit_widths && is_digit ? '0' : character, digit_width,
        (int) dots->dot_width, (int) dots->gap_horizontal
    );
}

static TextMetrics measure_text(const DottedTextLayerData *data, const int available_height) {
    TextMetrics metrics = {
        .dots = scale_dots(data, available_height),
        .digit_width = clay_get_settings()->DigitWidth,
    };

    if (!data->character_offset_overridden) {
        metrics.character_offset = 2.0f * metrics.dots.dot_width;
    } else if (data->character_offset_unit == DOTTED_TEXT_OFFSET_UNIT_BLOCKS) {
        metrics.character_offset = (float) data->character_offset_value * metrics.dots.dot_width;
    } else {
        const float character_offset = (float) data->character_offset_value * metrics.dots.scale;
        metrics.character_offset = (float) ((int) (character_offset + 0.5f));
    }
    if (data->fit_scale > 0.0f && metrics.character_offset > (float) data->fit_character_offset) {
        metrics.character_offset = (float) data->fit_character_offset;
    }

    const unsigned int length = data->text ? strlen(data->text) : 0;
    for (unsigned int i = 0; i < length; i++) {
        metrics.text_width += (float) character_cell_width(data, data->text[i], metrics.digit_width, &metrics.dots);
        if (i + 1 < length) {
            metrics.text_width += metrics.character_offset;
        }
    }

    return metrics;
}

static void update_proc(DottedTextLayer *dotted_text_layer, GContext *ctx) {
    GRect bounds = layer_get_bounds(dotted_text_layer);

    // get data associated with current layer
    DottedTextLayerData *data = get_layer_data(dotted_text_layer);
    if (!data->text) {
        return;
    }

    const TextMetrics metrics = measure_text(data, bounds.size.h);
    const DotMetrics *dots = &metrics.dots;

    const float text_height = (5.0f * dots->dot_height) + (4.0f * dots->gap_vertical);
    float start_y = 0;
    if (data->vertical_alignment == VERTICAL_ALIGN_CENTER || data->fit_scale > 0.0f) {
        start_y = ((float) bounds.size.h - text_height) / 2.0f;
    } else if (data->vertical_alignment == VERTICAL_ALIGN_BOTTOM) {
        start_y = (float) bounds.size.h - text_height;
    }
    if (start_y < 0) {
        start_y = 0;
    }

    const unsigned int length = strlen(data->text);

    float current_start_x = 0;
    if (data->horizontal_alignment == HORIZONTAL_ALIGN_CENTER) {
        current_start_x = ((float) bounds.size.w - metrics.text_width) / 2.0f;
    } else if (data->horizontal_alignment == HORIZONTAL_ALIGN_RIGHT) {
        current_start_x = (float) bounds.size.w - metrics.text_width;
    }
    if (current_start_x < 0) {
        current_start_x = 0;
    }

    for (unsigned int i = 0; i < length; i++) {
        char current_character = data->text[i];

        const int cell_width = character_cell_width(data, current_character, metrics.digit_width, dots);
        const int width = pixel_matrix_drawer_char_pixel_width(
            current_character, metrics.digit_width, (int) dots->dot_width, (int) dots->gap_horizontal
        );
        pixel_matrix_drawer_draw_char(
            ctx,
            current_start_x + (float) ((cell_width - width) / 2), start_y,
            current_character,
            data->text_color,
            dots->dot_width, dots->dot_height,
            dots->gap_horizontal, dots->gap_vertical,
            false,
            metrics.digit_width
        );
        current_start_x += (float) cell_width;
        if (i + 1 < length) {
            current_start_x += metrics.character_offset;
        }
    }
}

DottedTextLayer *dotted_text_layer_create(GRect bounds) {
    // create the layer with an additional data section
    DottedTextLayer *dotted_text_layer = layer_create_with_data(bounds, sizeof(DottedTextLayerData));
    DottedTextLayerData *data = get_layer_data(dotted_text_layer);
    data->text = NULL;
    data->horizontal_alignment = HORIZONTAL_ALIGN_LEFT;
    data->vertical_alignment = VERTICAL_ALIGN_TOP;
    data->character_offset_overridden = false;

    data->character_offset_value = 0;
    data->character_offset_unit = DOTTED_TEXT_OFFSET_UNIT_PIXELS;
    data->scale_factor = 1.0f;
    data->fit_scale = 0.0f;
    data->fit_gap = 0;
    data->fit_character_offset = 0;
    data->auto_scale = true;
    data->use_custom_metrics = false;
    data->equal_digit_widths = false;
    data->custom_dot_width = 0;
    data->custom_dot_height = 0;
    data->custom_gap_horizontal = 0;
    data->custom_gap_vertical = 0;
    data->text_color = GColorBlack;

    // connect with update method
    layer_set_update_proc(dotted_text_layer, update_proc);


    return dotted_text_layer;
}

void dotted_text_layer_set_text(DottedTextLayer *dotted_text_layer, const char *text) {
    if (!dotted_text_layer) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "DottedTextLayer is NULL!");
        return;
    }

    // get data associated with layer
    DottedTextLayerData *data = get_layer_data(dotted_text_layer);
    // free any existing old text
    if (data->text) {
        free(data->text);
        data->text = NULL;
    }

    if (!text) {
        layer_mark_dirty(dotted_text_layer);
        return;
    }

    // allocate memory for text
    data->text = malloc(sizeof(char) * strlen(text) + 1);
    if (!data->text) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to allocate memory for text!");
        return;
    }
    // copy passed in text to struct
    strcpy(data->text, text);

    // mark dirty to trigger redraw
    layer_mark_dirty(dotted_text_layer);
}

void dotted_text_layer_set_horizontal_alignment(
    DottedTextLayer *dotted_text_layer,
    HorizontalAlignment alignment
) {
    if (!dotted_text_layer) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "DottedTextLayer is NULL!");
        return;
    }

    if (alignment != HORIZONTAL_ALIGN_LEFT &&
        alignment != HORIZONTAL_ALIGN_CENTER &&
        alignment != HORIZONTAL_ALIGN_RIGHT) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Invalid horizontal alignment!");
        return;
    }

    DottedTextLayerData *data = get_layer_data(dotted_text_layer);
    data->horizontal_alignment = alignment;

    layer_mark_dirty(dotted_text_layer);
}

void dotted_text_layer_set_vertical_alignment(
    DottedTextLayer *dotted_text_layer,
    VerticalAlignment alignment
) {
    if (!dotted_text_layer) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "DottedTextLayer is NULL!");
        return;
    }

    if (alignment != VERTICAL_ALIGN_TOP &&
        alignment != VERTICAL_ALIGN_CENTER &&
        alignment != VERTICAL_ALIGN_BOTTOM) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Invalid vertical alignment!");
        return;
    }

    DottedTextLayerData *data = get_layer_data(dotted_text_layer);
    data->vertical_alignment = alignment;
    layer_mark_dirty(dotted_text_layer);
}

void dotted_text_layer_set_color(DottedTextLayer *dotted_text_layer, GColor color) {
    if (!dotted_text_layer) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "DottedTextLayer is NULL!");
        return;
    }

    // get data associated with layer
    DottedTextLayerData *data = get_layer_data(dotted_text_layer);

    // set the text color in struct
    data->text_color = color;

    // mark dirty to trigger redraw
    layer_mark_dirty(dotted_text_layer);
}

void dotted_text_layer_set_scale_factor(DottedTextLayer *dotted_text_layer, float scale_factor) {
    if (!dotted_text_layer) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "DottedTextLayer is NULL!");
        return;
    }

    if (scale_factor <= 0.0f) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Scale factor needs to be > 0!");
        return;
    }

    // get data associated with layer
    DottedTextLayerData *data = get_layer_data(dotted_text_layer);

    // set the scale factor in struct
    data->scale_factor = scale_factor;
    data->auto_scale = false;

    // mark dirty to trigger redraw
    layer_mark_dirty(dotted_text_layer);
}

void dotted_text_layer_set_character_offset(
    DottedTextLayer *dotted_text_layer,
    const int value,
    const DottedTextOffsetUnit unit
) {
    if (!dotted_text_layer) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "DottedTextLayer is NULL!");
        return;
    }

    if (value < 0) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Character offset needs to be >= 0!");
        return;
    }

    if (unit != DOTTED_TEXT_OFFSET_UNIT_PIXELS && unit != DOTTED_TEXT_OFFSET_UNIT_BLOCKS) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Invalid character offset unit!");
        return;
    }

    DottedTextLayerData *data = get_layer_data(dotted_text_layer);
    data->character_offset_overridden = true;
    data->character_offset_value = value;
    data->character_offset_unit = unit;
    layer_mark_dirty(dotted_text_layer);
}

void dotted_text_layer_set_auto_scale(DottedTextLayer *dotted_text_layer, bool enabled) {
    if (!dotted_text_layer) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "DottedTextLayer is NULL!");
        return;
    }

    DottedTextLayerData *data = get_layer_data(dotted_text_layer);
    data->auto_scale = enabled;
    layer_mark_dirty(dotted_text_layer);
}

void dotted_text_layer_set_custom_metrics(
    DottedTextLayer *dotted_text_layer,
    const int dot_width,
    const int dot_height,
    const int gap_horizontal,
    const int gap_vertical
) {
    if (!dotted_text_layer) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "DottedTextLayer is NULL!");
        return;
    }

    if (dot_width < 1 || dot_height < 1 || gap_horizontal < 0 || gap_vertical < 0) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Dot size must be >= 1 and gaps must be >= 0");
        return;
    }

    DottedTextLayerData *data = get_layer_data(dotted_text_layer);
    data->use_custom_metrics = true;
    data->custom_dot_width = dot_width;
    data->custom_dot_height = dot_height;
    data->custom_gap_horizontal = gap_horizontal;
    data->custom_gap_vertical = gap_vertical;
    layer_mark_dirty(dotted_text_layer);
}

void dotted_text_layer_set_equal_digit_widths(DottedTextLayer *dotted_text_layer, const bool enabled) {
    if (!dotted_text_layer) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "DottedTextLayer is NULL!");
        return;
    }

    get_layer_data(dotted_text_layer)->equal_digit_widths = enabled;
    layer_mark_dirty(dotted_text_layer);
}

int dotted_text_layer_get_content_width(DottedTextLayer *dotted_text_layer) {
    if (!dotted_text_layer) {
        return 0;
    }

    const DottedTextLayerData *data = get_layer_data(dotted_text_layer);
    if (!data->text) {
        return 0;
    }

    const GRect bounds = layer_get_bounds(dotted_text_layer);
    return (int) (measure_text(data, bounds.size.h).text_width + 0.5f);
}

float dotted_text_layer_get_dot_width(const DottedTextLayer *dotted_text_layer) {
    if (!dotted_text_layer) {
        return 0.0f;
    }

    return scale_dots(get_layer_data(dotted_text_layer), layer_get_bounds(dotted_text_layer).size.h).dot_width;
}

int dotted_text_layer_get_character_offset(const DottedTextLayer *dotted_text_layer) {
    if (!dotted_text_layer) {
        return 0;
    }

    const int available_height = layer_get_bounds(dotted_text_layer).size.h;
    return (int) measure_text(get_layer_data(dotted_text_layer), available_height).character_offset;
}

static void set_fit(
    DottedTextLayer *const layers[], const int layer_count, const float scale, const int gap, const int character_offset
) {
    for (int i = 0; i < layer_count; i++) {
        if (layers[i]) {
            DottedTextLayerData *data = get_layer_data(layers[i]);
            data->fit_scale = scale;
            data->fit_gap = gap;
            data->fit_character_offset = character_offset;
        }
    }
}

bool dotted_text_layers_fit_width(
    DottedTextLayer *const layers[],
    const int layer_count,
    const int available_width,
    int (*get_width)(void *context),
    void *context
) {
    set_fit(layers, layer_count, 0.0f, 0, 0);
    int width = get_width(context);
    if (width <= available_width) {
        return true;
    }
    if (layer_count <= 0 || !layers[0]) {
        return false;
    }

    const DottedTextLayerData *data = get_layer_data(layers[0]);
    const int available_height = layer_get_bounds(layers[0]).size.h;
    float scale = scale_dots(data, available_height).scale;

    while (scale >= FIT_SCALE_MIN) {
        // The dots should look the same in all rows, so the space between the characters gets narrower first, then the
        // gaps between the dots, and the dots only shrink if that isn't enough. The gaps keep at least one pixel, unless
        // there are none anyway (the time).
        set_fit(layers, layer_count, scale, UINT8_MAX, UINT8_MAX);
        int gap = (int) scale_dots(data, available_height).gap_horizontal;
        do {
            set_fit(layers, layer_count, scale, gap, UINT8_MAX);
            const TextMetrics metrics = measure_text(data, available_height);
            const int narrowest = narrowest_character_offset(data, &metrics.dots);
            int character_offset = (int) metrics.character_offset;
            do {
                set_fit(layers, layer_count, scale, gap, character_offset);
                width = get_width(context);
                if (width <= available_width) {
                    return true;
                }
                character_offset--;
            } while (character_offset >= narrowest);
            gap--;
        } while (gap >= 1);

        scale -= FIT_SCALE_STEP;
    }

    return false;
}

static int get_content_width_of_context(void *context) {
    return dotted_text_layer_get_content_width(context);
}

bool dotted_text_layer_fit_width(DottedTextLayer *dotted_text_layer) {
    if (!dotted_text_layer) {
        return false;
    }

    const int available_width = layer_get_bounds(dotted_text_layer).size.w;
    const bool fits = dotted_text_layers_fit_width(
        &dotted_text_layer, 1, available_width, get_content_width_of_context, dotted_text_layer
    );
    layer_mark_dirty(dotted_text_layer);
    return fits;
}

void dotted_text_layer_destroy(DottedTextLayer *dotted_text_layer) {
    if (!dotted_text_layer) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "DottedTextLayer is NULL!");
        return;
    }

    DottedTextLayerData *data = get_layer_data(dotted_text_layer);
    if (data->text) {
        free(data->text);
        data->text = NULL;
    }

    layer_destroy(dotted_text_layer);
}

#include "dot_metrics.h"

#define DOT_MATRIX_GAPS (DOT_MATRIX_ROWS - 1)

static int round_to_int(const float value) {
    return (int) (value + 0.5f);
}

static float auto_scale_for_height(
    const int dot_height,
    const int gap_vertical,
    const int available_height,
    const DottedTextRenderingMode mode
) {
    const int base_height = (DOT_MATRIX_ROWS * dot_height) + (DOT_MATRIX_GAPS * gap_vertical);
    if (base_height <= 0 || available_height <= 0) {
        return 1.0f;
    }

    float scale = (float) available_height / (float) base_height;

    if (mode == DOTTED_TEXT_RENDERING_MODE_PIXEL_PERFECT) {
        // Calculate the total height with current scale using rounding.
        const int scaled_h = round_to_int((float) dot_height * scale);
        const int scaled_g = round_to_int((float) gap_vertical * scale);
        const int total_h = DOT_MATRIX_ROWS * scaled_h + DOT_MATRIX_GAPS * scaled_g;

        if (total_h > available_height) {
            // If rounded values exceed available height, apply a safe algebraic lower bound.
            // The maximum possible rounding error for 9 segments is 4.5 pixels.
            scale = ((float) available_height - 4.5f) / (float) base_height;
            if (scale <= 0.0f) {
                scale = 0.1f; // Minimum fallback scale
            }
        }
    }

    return scale;
}

DotBaseMetrics dot_metrics_base_from_settings(const ClaySettings *settings) {
    return (DotBaseMetrics){
        .dot_width = settings->DotWidth,
        .dot_height = settings->DotHeight,
        .gap_horizontal = settings->DotHorizontalGap,
        .gap_vertical = settings->DotVerticalGap,
    };
}

DotMetrics dot_metrics_scale(
    const DotBaseMetrics base,
    const bool auto_scale,
    const float manual_scale,
    const int available_height,
    const DottedTextRenderingMode mode
) {
    float scale = auto_scale
                      ? auto_scale_for_height(base.dot_height, base.gap_vertical, available_height, mode)
                      : manual_scale;
    if (scale <= 0.0f) {
        scale = 1.0f;
    }

    DotMetrics metrics = {
        .scale = scale,
        .dot_width = (float) base.dot_width * scale,
        .dot_height = (float) base.dot_height * scale,
        .gap_horizontal = (float) base.gap_horizontal * scale,
        .gap_vertical = (float) base.gap_vertical * scale,
    };

    if (mode == DOTTED_TEXT_RENDERING_MODE_PIXEL_PERFECT) {
        metrics.dot_width = (float) round_to_int(metrics.dot_width);
        metrics.dot_height = (float) round_to_int(metrics.dot_height);
        metrics.gap_horizontal = (float) round_to_int(metrics.gap_horizontal);
        metrics.gap_vertical = (float) round_to_int(metrics.gap_vertical);

        // Small dots must not be rounded to 0, they would be invisible
        if (metrics.dot_width < 1.0f) {
            metrics.dot_width = 1.0f;
        }
        if (metrics.dot_height < 1.0f) {
            metrics.dot_height = 1.0f;
            // The scale didn't account for the larger dots, take their height from the gaps
            const int height_for_gaps = available_height - DOT_MATRIX_ROWS;
            const int max_gap = height_for_gaps > 0 ? height_for_gaps / DOT_MATRIX_GAPS : 0;
            if (metrics.gap_vertical > (float) max_gap) {
                metrics.gap_vertical = (float) max_gap;
            }
        }
    }

    return metrics;
}

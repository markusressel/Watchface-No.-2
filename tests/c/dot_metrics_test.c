#include "unity/unity.h"
#include <pebble.h>

#include "../../src/c/ui/graphics/dot_metrics.c"

void setUp(void) {}

void tearDown(void) {}

static int matrix_height(const DotMetrics metrics) {
    return (int) (5 * metrics.dot_height + 4 * metrics.gap_vertical);
}

void test_manual_scale(void) {
    const DotBaseMetrics base = {.dot_width = 3, .dot_height = 2, .gap_horizontal = 1, .gap_vertical = 4};
    const DotMetrics metrics = dot_metrics_scale(base, false, 2.0f, 10, DOTTED_TEXT_RENDERING_MODE_PIXEL_PERFECT);

    TEST_ASSERT_EQUAL_FLOAT(6, metrics.dot_width);
    TEST_ASSERT_EQUAL_FLOAT(4, metrics.dot_height);
    TEST_ASSERT_EQUAL_FLOAT(2, metrics.gap_horizontal);
    TEST_ASSERT_EQUAL_FLOAT(8, metrics.gap_vertical);
}

void test_subpixel_mode_does_not_round(void) {
    const DotBaseMetrics base = {.dot_width = 3, .dot_height = 3, .gap_horizontal = 1, .gap_vertical = 1};
    const DotMetrics metrics = dot_metrics_scale(base, false, 1.5f, 10, DOTTED_TEXT_RENDERING_MODE_SUBPIXEL);

    TEST_ASSERT_EQUAL_FLOAT(4.5f, metrics.dot_width);
    TEST_ASSERT_EQUAL_FLOAT(1.5f, metrics.gap_vertical);
}

void test_auto_scaled_dots_are_visible_and_fit(void) {
    // Every combination the config page allows. The matrix needs at least one pixel per row.
    for (int dot = 1; dot <= 5; dot++) {
        for (int gap = 1; gap <= 5; gap++) {
            for (int height = 5; height <= 120; height++) {
                // The dot width is independent of the height, 1 is the smallest one
                const DotBaseMetrics base = {
                    .dot_width = 1, .dot_height = dot, .gap_horizontal = gap, .gap_vertical = gap
                };
                const DotMetrics metrics = dot_metrics_scale(
                    base, true, 1.0f, height, DOTTED_TEXT_RENDERING_MODE_PIXEL_PERFECT
                );

                char message[64];
                snprintf(message, sizeof(message), "dot height %d, gap %d, row height %d", dot, gap, height);
                TEST_ASSERT_TRUE_MESSAGE(metrics.dot_width >= 1, message);
                TEST_ASSERT_TRUE_MESSAGE(metrics.dot_height >= 1, message);
                TEST_ASSERT_TRUE_MESSAGE(matrix_height(metrics) <= height, message);
            }
        }
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_manual_scale);
    RUN_TEST(test_subpixel_mode_does_not_round);
    RUN_TEST(test_auto_scaled_dots_are_visible_and_fit);
    return UNITY_END();
}

#include "unity/unity.h"
#include <stdbool.h>
#include <string.h>
#include "pebble/pebble.h"

// Mock dependencies
#include "../../src/c/settings/clay_settings.h"
#include "../../src/c/ui/theme.h"
#include "../../src/c/ui/layer/dotted_text_layer.h"
#include "../../src/c/ui/layer_factory.h"
#include "../../src/c/ui/ui_state.h"

ClaySettings s_settings;
ClaySettings *clay_get_settings() { return &s_settings; }

static Theme s_theme = {
    .DateTextColor = {.argb = 0b11111111}
};
Theme *theme_get_theme() { return &s_theme; }

// DottedTextLayer mocks
static char s_last_dotted_text[32];
static char s_last_weekday_text[16] = "";
static char s_last_day_text[8] = "";
static char s_last_sep1_text[4] = "";
static char s_last_month_text[8] = "";
static char s_last_sep2_text[4] = "";
static char s_last_year_text[8] = "";

static DottedTextLayer *s_mock_weekday_layer = NULL;
static DottedTextLayer *s_mock_day_layer = NULL;
static DottedTextLayer *s_mock_sep1_layer = NULL;
static DottedTextLayer *s_mock_month_layer = NULL;
static DottedTextLayer *s_mock_sep2_layer = NULL;
static DottedTextLayer *s_mock_year_layer = NULL;

void dotted_text_layer_set_text(DottedTextLayer *dotted_text_layer, const char *text) {
    char *dest = NULL;
    size_t size = 0;
    if (dotted_text_layer == s_mock_weekday_layer) {
        dest = s_last_weekday_text;
        size = sizeof(s_last_weekday_text);
    } else if (dotted_text_layer == s_mock_day_layer) {
        dest = s_last_day_text;
        size = sizeof(s_last_day_text);
    } else if (dotted_text_layer == s_mock_sep1_layer) {
        dest = s_last_sep1_text;
        size = sizeof(s_last_sep1_text);
    } else if (dotted_text_layer == s_mock_month_layer) {
        dest = s_last_month_text;
        size = sizeof(s_last_month_text);
    } else if (dotted_text_layer == s_mock_sep2_layer) {
        dest = s_last_sep2_text;
        size = sizeof(s_last_sep2_text);
    } else if (dotted_text_layer == s_mock_year_layer) {
        dest = s_last_year_text;
        size = sizeof(s_last_year_text);
    }

    if (dest) {
        if (text) {
            strncpy(dest, text, size - 1);
            dest[size - 1] = '\0';
        } else {
            dest[0] = '\0';
        }
    }

    s_last_dotted_text[0] = '\0';
    if (s_last_weekday_text[0] != '\0') {
        strcat(s_last_dotted_text, s_last_weekday_text);
        strcat(s_last_dotted_text, " ");
    }
    if (s_last_day_text[0] != '\0') {
        strcat(s_last_dotted_text, s_last_day_text);
    }
    if (s_last_sep1_text[0] != '\0') {
        strcat(s_last_dotted_text, s_last_sep1_text);
    }
    if (s_last_month_text[0] != '\0') {
        strcat(s_last_dotted_text, s_last_month_text);
    }
    if (s_last_sep2_text[0] != '\0') {
        strcat(s_last_dotted_text, s_last_sep2_text);
    }
    if (s_last_year_text[0] != '\0') {
        strcat(s_last_dotted_text, s_last_year_text);
    }
}
void dotted_text_layer_set_color(DottedTextLayer *dotted_text_layer, GColor color) {}
void dotted_text_layer_set_auto_scale(DottedTextLayer *dotted_text_layer, bool enabled) {}
void dotted_text_layer_set_scale_factor(DottedTextLayer *dotted_text_layer, float scale) {}
int dotted_text_layer_get_content_width(DottedTextLayer *dotted_text_layer) { return 10; }
int dotted_text_layer_get_character_offset(const DottedTextLayer *dotted_text_layer) { return 36; }
bool dotted_text_layers_fit_width(DottedTextLayer *const layers[], int layer_count, int available_width, int (*get_width)(void *context), void *context) {
    return true;
}
void dotted_text_layer_destroy(DottedTextLayer *dotted_text_layer) { free(dotted_text_layer); }

#include "ui_state_mock.h"

// layer_factory.h mocks
LayerBuilder layer_builder_from_rect(Layer *parent, GRect bounds) {
    return (LayerBuilder){
        .parent = parent,
        .bounds = bounds,
    };
}
Layer* layer_factory_create_custom_layer_with_data(LayerBuilder builder, LayerUpdateProc update_proc, size_t data_size) {
    Layer *layer = layer_create_with_data(builder.bounds, data_size);
    layer_set_update_proc(layer, update_proc);
    return layer;
}
DottedTextLayer *layer_factory_create_dotted_text_layer(LayerBuilder builder, GColor color, HorizontalAlignment h_align, VerticalAlignment v_align, const char *text) {
    DottedTextLayer *layer = (DottedTextLayer *)layer_create(builder.bounds);
    if (s_mock_weekday_layer == NULL) {
        s_mock_weekday_layer = layer;
    } else if (s_mock_day_layer == NULL) {
        s_mock_day_layer = layer;
    } else if (s_mock_sep1_layer == NULL) {
        s_mock_sep1_layer = layer;
    } else if (s_mock_month_layer == NULL) {
        s_mock_month_layer = layer;
    } else if (s_mock_sep2_layer == NULL) {
        s_mock_sep2_layer = layer;
    } else if (s_mock_year_layer == NULL) {
        s_mock_year_layer = layer;
    }
    if (text) {
        dotted_text_layer_set_text(layer, (char *)text);
    }
    return layer;
}
static int s_frame_x_day;
static int s_frame_x_sep1;
void layer_set_frame(Layer *layer, GRect frame) {
    if (layer == s_mock_day_layer) s_frame_x_day = frame.origin.x;
    if (layer == s_mock_sep1_layer) s_frame_x_sep1 = frame.origin.x;
}

#include <time.h>

static time_t s_mock_time_val = 0;
static struct tm s_mock_tm_val;

static time_t mock_time(time_t *t) {
    if (t) *t = s_mock_time_val;
    return s_mock_time_val;
}

static struct tm *mock_localtime(const time_t *t) {
    return &s_mock_tm_val;
}

#define time mock_time
#define localtime mock_localtime
#include "../../src/c/ui/layer/date.c"
#undef time
#undef localtime

static void forget_layers(void) {
    s_mock_weekday_layer = NULL;
    s_mock_day_layer = NULL;
    s_mock_sep1_layer = NULL;
    s_mock_month_layer = NULL;
    s_mock_sep2_layer = NULL;
    s_mock_year_layer = NULL;
}

void setUp(void) {
    memset(&s_settings, 0, sizeof(ClaySettings));
    s_settings.DotScaleFactor = 1.0f;
    s_settings.DateZeroPadding = true;
    s_row_count = 0;
    memset(s_last_dotted_text, 0, sizeof(s_last_dotted_text));
    memset(s_last_weekday_text, 0, sizeof(s_last_weekday_text));
    memset(s_last_day_text, 0, sizeof(s_last_day_text));
    memset(s_last_sep1_text, 0, sizeof(s_last_sep1_text));
    memset(s_last_month_text, 0, sizeof(s_last_month_text));
    memset(s_last_sep2_text, 0, sizeof(s_last_sep2_text));
    memset(s_last_year_text, 0, sizeof(s_last_year_text));
    forget_layers();

    // Default mock date: January 1, 2026 (Thursday)
    memset(&s_mock_tm_val, 0, sizeof(struct tm));
    s_mock_tm_val.tm_mday = 1;
    s_mock_tm_val.tm_mon = 0; // January
    s_mock_tm_val.tm_year = 126; // 2026
    s_mock_tm_val.tm_wday = 4; // Thursday
}

void tearDown(void) {}

void test_date_layer_create_destroy(void) {
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);
    TEST_ASSERT_NOT_NULL(layer);
    destroy_date_layer(layer);
}

static void get_expected_date(char *dest, size_t dest_size, bool show_weekday, bool weekday_upper, bool show_year, bool zero_padding) {
    struct tm *tick_time = &s_mock_tm_val;
    char date_format[32] = "";
    if (show_weekday) {
        strcat(date_format, "%a ");
    }
    strcat(date_format, "%d.%m");
    if (show_year) {
        strcat(date_format, ".%y");
    }
    strftime(dest, dest_size, date_format, tick_time);
    if (show_weekday) {
        int idxToDel = 2;
        memmove(&dest[idxToDel], &dest[idxToDel + 1], strlen(dest) - idxToDel);
        if (weekday_upper) {
            for (int j = 0; j < 2; j++) {
                dest[j] = UPPER(dest[j]);
            }
        }
    }
    if (!zero_padding) {
        char *p = dest;
        if (show_weekday) {
            while (*p && *p != ' ') {
                p++;
            }
            if (*p == ' ') {
                p++;
            }
        }
        if (*p == '0') {
            memmove(p, p + 1, strlen(p + 1) + 1);
        }
        while (*p && *p != '.') {
            p++;
        }
        if (*p == '.') {
            p++;
            if (*p == '0') {
                memmove(p, p + 1, strlen(p + 1) + 1);
            }
        }
    }
}

void test_update_date_format_basic(void) {
    s_settings.ShowWeekdayAbbreviation = false;
    s_settings.ShowYear = false;
    s_settings.DateZeroPadding = true;
    
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);
    
    char expected[32];
    get_expected_date(expected, sizeof(expected), false, false, false, true);
    TEST_ASSERT_EQUAL_STRING(expected, s_last_dotted_text);
    
    destroy_date_layer(layer);
}

void test_update_date_format_with_year(void) {
    s_settings.ShowWeekdayAbbreviation = false;
    s_settings.ShowYear = true;
    s_settings.DateZeroPadding = true;
    
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);
    
    char expected[32];
    get_expected_date(expected, sizeof(expected), false, false, true, true);
    TEST_ASSERT_EQUAL_STRING(expected, s_last_dotted_text);
    
    destroy_date_layer(layer);
}

void test_update_date_format_with_weekday(void) {
    s_settings.ShowWeekdayAbbreviation = true;
    s_settings.ShowYear = false;
    s_settings.WeekdayAbbreviationUppercase = true;
    s_settings.DateZeroPadding = true;
    
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);
    
    char expected[32];
    get_expected_date(expected, sizeof(expected), true, true, false, true);
    TEST_ASSERT_EQUAL_STRING(expected, s_last_dotted_text);
    
    destroy_date_layer(layer);
}

void test_update_date_format_with_weekday_lowercase(void) {
    s_settings.ShowWeekdayAbbreviation = true;
    s_settings.ShowYear = false;
    s_settings.WeekdayAbbreviationUppercase = false;
    s_settings.DateZeroPadding = true;
    
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);
    
    char expected[32];
    get_expected_date(expected, sizeof(expected), true, false, false, true);
    TEST_ASSERT_EQUAL_STRING(expected, s_last_dotted_text);
    
    destroy_date_layer(layer);
}

void test_update_date_triggers_from_ui_state(void) {
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);
    
    s_row_count = 1;
    s_mock_widgets[0] = WIDGET_DATE;
    s_mock_layers[0] = layer;
    
    update_date();
    TEST_ASSERT_TRUE(strlen(s_last_dotted_text) > 0);
    
    destroy_date_layer(layer);
}

void test_update_date_format_unpadded_basic(void) {
    s_settings.ShowWeekdayAbbreviation = false;
    s_settings.ShowYear = false;
    s_settings.DateZeroPadding = false;

    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);

    char expected[32];
    get_expected_date(expected, sizeof(expected), false, false, false, false);
    TEST_ASSERT_EQUAL_STRING(expected, s_last_dotted_text);

    destroy_date_layer(layer);
}

void test_update_date_format_unpadded_with_year(void) {
    s_settings.ShowWeekdayAbbreviation = false;
    s_settings.ShowYear = true;
    s_settings.DateZeroPadding = false;

    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);

    char expected[32];
    get_expected_date(expected, sizeof(expected), false, false, true, false);
    TEST_ASSERT_EQUAL_STRING(expected, s_last_dotted_text);

    destroy_date_layer(layer);
}

void test_update_date_format_unpadded_with_weekday(void) {
    s_settings.ShowWeekdayAbbreviation = true;
    s_settings.ShowYear = false;
    s_settings.WeekdayAbbreviationUppercase = true;
    s_settings.DateZeroPadding = false;

    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);

    char expected[32];
    get_expected_date(expected, sizeof(expected), true, true, false, false);
    TEST_ASSERT_EQUAL_STRING(expected, s_last_dotted_text);

    destroy_date_layer(layer);
}

void test_update_date_format_unpadded_with_weekday_lowercase(void) {
    s_settings.ShowWeekdayAbbreviation = true;
    s_settings.ShowYear = false;
    s_settings.WeekdayAbbreviationUppercase = false;
    s_settings.DateZeroPadding = false;

    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);

    char expected[32];
    get_expected_date(expected, sizeof(expected), true, false, false, false);
    TEST_ASSERT_EQUAL_STRING(expected, s_last_dotted_text);

    destroy_date_layer(layer);
}

void test_update_date_format_unpadded_no_leading_zeros(void) {
    s_mock_tm_val.tm_mday = 25;
    s_mock_tm_val.tm_mon = 11; // December
    s_mock_tm_val.tm_year = 126; // 2026
    s_mock_tm_val.tm_wday = 5; // Friday

    s_settings.ShowWeekdayAbbreviation = true;
    s_settings.ShowYear = true;
    s_settings.WeekdayAbbreviationUppercase = true;
    s_settings.DateZeroPadding = false;

    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);

    char expected[32];
    get_expected_date(expected, sizeof(expected), true, true, true, false);
    TEST_ASSERT_EQUAL_STRING(expected, s_last_dotted_text);

    destroy_date_layer(layer);
}

void test_date_layer_create_auto_scale(void) {
    s_settings.DotAutoScale = true;
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 30) };
    Layer *layer = create_date_layer(builder);
    TEST_ASSERT_NOT_NULL(layer);
    destroy_date_layer(layer);
}

void test_date_spacing_matches_the_dots(void) {
    LayerBuilder builder = { .bounds = GRect(0, 0, 144, 168) };
    Layer *layer = create_date_layer(builder);

    date_layer_update_proc(layer, NULL);

    // 10px is the mocked content width, the characters are separated by 2 dots of 18px
    TEST_ASSERT_EQUAL_INT(10 + 36, s_frame_x_sep1 - s_frame_x_day);
    destroy_date_layer(layer);
}

static void assert_date(const DateFormat format, const bool show_year, const bool zero_padding, const char *expected) {
    s_settings.DateFormat = format;
    s_settings.ShowYear = show_year;
    s_settings.DateZeroPadding = zero_padding;
    forget_layers();
    Layer *layer = create_date_layer((LayerBuilder){.bounds = GRect(0, 0, 144, 30)});
    TEST_ASSERT_EQUAL_STRING(expected, s_last_dotted_text);
    destroy_date_layer(layer);
}

void test_date_formats(void) {
    s_mock_tm_val.tm_mday = 3;
    s_mock_tm_val.tm_mon = 11; // December
    assert_date(DATE_FORMAT_DAY_MONTH_DOTS, true, true, "03.12.26");
    assert_date(DATE_FORMAT_MONTH_DAY, false, true, "12/03");
    assert_date(DATE_FORMAT_MONTH_DAY, true, false, "12/3/26");
    assert_date(DATE_FORMAT_DAY_MONTH, false, false, "3/12");
    assert_date(DATE_FORMAT_DAY_MONTH, true, true, "03/12/26");
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_date_layer_create_destroy);
    RUN_TEST(test_update_date_format_basic);
    RUN_TEST(test_update_date_format_with_year);
    RUN_TEST(test_update_date_format_with_weekday);
    RUN_TEST(test_update_date_format_with_weekday_lowercase);
    RUN_TEST(test_update_date_triggers_from_ui_state);
    RUN_TEST(test_update_date_format_unpadded_basic);
    RUN_TEST(test_update_date_format_unpadded_with_year);
    RUN_TEST(test_update_date_format_unpadded_with_weekday);
    RUN_TEST(test_update_date_format_unpadded_with_weekday_lowercase);
    RUN_TEST(test_update_date_format_unpadded_no_leading_zeros);
    RUN_TEST(test_date_layer_create_auto_scale);
    RUN_TEST(test_date_spacing_matches_the_dots);
    RUN_TEST(test_date_formats);
    return UNITY_END();
}

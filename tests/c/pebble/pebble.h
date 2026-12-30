#pragma once

#include <stdio.h>  // For printf
#include <stdint.h> // For uint32_t (if needed by other Pebble types)
#include <stdbool.h> // For bool
#include <string.h>
#include <time.h>
#include <stdlib.h>
typedef struct tm tm;

// --- Memory Tracking Mocks ---
typedef struct {
    size_t size;
    uint32_t magic;
} MockAllocHeader;

#define MOCK_ALLOC_MAGIC 0x1A2B3C4D

static size_t s_mock_allocated_bytes = 0;
static size_t s_mock_peak_allocated_bytes = 0;
static int s_mock_alloc_count = 0;

static inline void *mock_tracked_malloc(size_t size) {
    if (size == 0) return NULL;
    MockAllocHeader *header = (MockAllocHeader *) malloc(sizeof(MockAllocHeader) + size);
    if (!header) return NULL;
    header->size = size;
    header->magic = MOCK_ALLOC_MAGIC;
    s_mock_allocated_bytes += size;
    if (s_mock_allocated_bytes > s_mock_peak_allocated_bytes) {
        s_mock_peak_allocated_bytes = s_mock_allocated_bytes;
    }
    s_mock_alloc_count++;
    return (void *)(header + 1);
}

static inline void mock_tracked_free(void *ptr) {
    if (!ptr) return;
    MockAllocHeader *header = (MockAllocHeader *)ptr - 1;
    if (header->magic == MOCK_ALLOC_MAGIC) {
        s_mock_allocated_bytes -= header->size;
        s_mock_alloc_count--;
        header->magic = 0;
        free(header);
    } else {
        free(ptr);
    }
}

#define malloc(s) mock_tracked_malloc(s)
#define free(p) mock_tracked_free(p)

static inline void mock_memory_reset() {
    s_mock_allocated_bytes = 0;
    s_mock_peak_allocated_bytes = 0;
    s_mock_alloc_count = 0;
}

static inline size_t mock_memory_allocated_bytes() {
    return s_mock_allocated_bytes;
}

static inline size_t mock_memory_peak_allocated_bytes() {
    return s_mock_peak_allocated_bytes;
}

static inline int mock_memory_alloc_count() {
    return s_mock_alloc_count;
}
// --- End Memory Tracking Mocks ---

// Define PBL_COLOR for testing color-dependent functions.
// Define MOCK_PBL_BW before including this file to test a black and white platform (diorite, flint).
#ifndef MOCK_PBL_BW
#define PBL_COLOR
#endif

#define SECONDS_PER_HOUR 3600

// Mock Pebble APP_LOG for host testing
#define APP_LOG_LEVEL_DEBUG   1
#define APP_LOG_LEVEL_INFO    2
#define APP_LOG_LEVEL_WARNING 3
#define APP_LOG_LEVEL_ERROR   4

#define APP_LOG(level, fmt, ...) \
    do { \
        if (level >= APP_LOG_LEVEL_DEBUG) { \
            printf("[MOCK APP_LOG] " fmt "\n", ##__VA_ARGS__); \
        } \
    } while (0)

#define ARRAY_LENGTH(array) (sizeof((array)) / sizeof((array)[0]))

// Define common Pebble types if they are used in production code
// that includes pebble.h and is being tested.

// Mock GColor
typedef union GColor {
    uint8_t argb;
    struct {
        uint8_t b: 2;
        uint8_t g: 2;
        uint8_t r: 2;
        uint8_t a: 2;
    };
} GColor;

#ifndef ARRAY_LENGTH
#define ARRAY_LENGTH(array) (sizeof(array) / sizeof((array)[0]))
#endif

// Mock GColor constants (using arbitrary hex values for testing equality)
#define GColorBlack     ((GColor){.argb = 0b11000000}) // Example ARGB
#define GColorWhite     ((GColor){.argb = 0b11111111})
#define GColorRed       ((GColor){.argb = 0b11110000})
#define GColorGreen     ((GColor){.argb = 0b11001100})
#define GColorBlue      ((GColor){.argb = 0b11000011})
#define GColorYellow    ((GColor){.argb = 0b11111100})
#define GColorCyan      ((GColor){.argb = 0b11001111})
#define GColorMagenta   ((GColor){.argb = 0b11110011})
#define GColorOrange    ((GColor){.argb = 0b11110100})
#define GColorPurple    ((GColor){.argb = 0b11010010})
#define GColorPictonBlue ((GColor){.argb = 0b11011011}) // Mock Picton Blue
#define GColorDarkGray   ((GColor){.argb = 0b11010101}) // Mock Dark Gray
#define GColorBlueMoon   ((GColor){.argb = 0b11000111}) // Mock Blue Moon
#define GColorCobaltBlue ((GColor){.argb = 0b11000110}) // Mock Cobalt Blue
#define GColorChromeYellow ((GColor){.argb = 0b11111000}) // Mock Chrome Yellow
#define GColorVividCerulean ((GColor){.argb = 0b11001011}) // Mock Vivid Cerulean
#define GColorLightGray  ((GColor){.argb = 0b11101010}) // Mock Light Gray
#define GColorDukeBlue   ((GColor){.argb = 0b11000010}) // Mock Duke Blue
#define GColorOxfordBlue ((GColor){.argb = 0b11000001}) // Mock Oxford Blue
#define GColorClear     ((GColor){.argb = 0b00000000}) // Mock GColorClear
#define GColorPastelYellow ((GColor){.argb = 0b11111110})
#define GColorMintGreen   ((GColor){.argb = 0b11101110})
#define GColorCeleste     ((GColor){.argb = 0b11101111})
#define GColorBrilliantRose ((GColor){.argb = 0b11110110})
#define GColorRajah       ((GColor){.argb = 0b11111001})
#define GColorArmyGreen ((GColor){.argb = 0b11010100})
#define GColorBabyBlueEyes ((GColor){.argb = 0b11101011})
#define GColorBulgarianRose ((GColor){.argb = 0b11010000})
#define GColorCadetBlue ((GColor){.argb = 0b11011010})
#define GColorDarkCandyAppleRed ((GColor){.argb = 0b11100000})
#define GColorDarkGreen ((GColor){.argb = 0b11000100})
#define GColorElectricBlue ((GColor){.argb = 0b11011111})
#define GColorElectricUltramarine ((GColor){.argb = 0b11010011})
#define GColorFolly ((GColor){.argb = 0b11110001})
#define GColorIcterine ((GColor){.argb = 0b11111101})
#define GColorImperialPurple ((GColor){.argb = 0b11010001})
#define GColorIndigo ((GColor){.argb = 0b11010010})
#define GColorIslamicGreen ((GColor){.argb = 0b11001000})
#define GColorJaegerGreen ((GColor){.argb = 0b11001001})
#define GColorJazzberryJam ((GColor){.argb = 0b11100001})
#define GColorLavenderIndigo ((GColor){.argb = 0b11100111})
#define GColorLiberty ((GColor){.argb = 0b11010110})
#define GColorMayGreen ((GColor){.argb = 0b11011001})
#define GColorMediumAquamarine ((GColor){.argb = 0b11011110})
#define GColorMediumSpringGreen ((GColor){.argb = 0b11001110})
#define GColorMelon ((GColor){.argb = 0b11111010})
#define GColorMidnightGreen ((GColor){.argb = 0b11000101})
#define GColorPurpureus ((GColor){.argb = 0b11100110})
#define GColorRichBrilliantLavender ((GColor){.argb = 0b11111011})
#define GColorScreaminGreen ((GColor){.argb = 0b11011101})
#define GColorShockingPink ((GColor){.argb = 0b11110111})
#define GColorSpringBud ((GColor){.argb = 0b11101100})
#define GColorSunsetOrange ((GColor){.argb = 0b11110101})
#define GColorTiffanyBlue ((GColor){.argb = 0b11001010})
#define GColorVeryLightBlue ((GColor){.argb = 0b11010111})
#define GColorVividViolet ((GColor){.argb = 0b11100011})
#define GColorWindsorTan ((GColor){.argb = 0b11100100})

// Mock gcolor_equal function
static inline bool gcolor_equal(GColor c1, GColor c2) {
    return c1.argb == c2.argb;
}

static inline GColor GColorFromHEX(int hex) {
    return (GColor){.argb = (uint8_t) hex};
}

// Mock GFont
typedef void *GFont; // A simple void pointer for testing purposes

// Mock font keys
#define FONT_KEY_LECO_32_BOLD_NUMBERS ((const char*)1)
#define FONT_KEY_LECO_42_NUMBERS      ((const char*)2)
#define FONT_KEY_LECO_26_BOLD_NUMBERS_AM_PM ((const char*)3)
#define FONT_KEY_LECO_36_BOLD_NUMBERS ((const char*)4)
#define FONT_KEY_LECO_38_BOLD_NUMBERS ((const char*)5)
#define FONT_KEY_LECO_60_NUMBERS_AM_PM ((const char*)6)

// Mock fonts_get_system_font function
static inline GFont fonts_get_system_font(const char *font_key) {
    (void) font_key; // Suppress unused parameter warning
    return (GFont) 123; // Return a dummy non-NULL value
}

// Corrected GPoint and GSize definitions
typedef struct GPoint {
    int16_t x;
    int16_t y;
} GPoint;

typedef struct GSize {
    int16_t w;
    int16_t h;
} GSize;

typedef struct GRect {
    GPoint origin;
    GSize size;
} GRect;

static inline GPoint GPoint_construct(int16_t x, int16_t y) {
    return (GPoint){.x = x, .y = y};
}

#define GPoint(x, y) GPoint_construct(x, y)

static inline GRect GRect_construct(int16_t x, int16_t y, int16_t w, int16_t h) {
    return (GRect){.origin = {.x = x, .y = y}, .size = {.w = w, .h = h}};
}

static inline GSize GSize_construct(int16_t w, int16_t h) {
    return (GSize){.w = w, .h = h};
}

#define GSize(w, h) GSize_construct(w, h)

#define GRect(x, y, w, h) GRect_construct(x, y, w, h)


// Layer mocks
typedef void Layer;
typedef void GContext;
typedef void Window;

typedef void (*LayerUpdateProc)(Layer *layer, GContext *ctx);

static inline void window_set_background_color(Window *window, GColor color) {
    (void) window;
    (void) color;
}

static inline Layer *layer_create(GRect bounds) {
    return (Layer *) malloc(1); // Return dummy heap pointer
}

static inline Layer *layer_create_with_data(GRect bounds, size_t data_size) {
    return (Layer *) malloc(data_size > 0 ? data_size : 1);
}

static inline void layer_set_update_proc(Layer *layer, LayerUpdateProc update_proc) {
    (void) layer;
    (void) update_proc;
}

static inline void layer_add_child(Layer *parent, Layer *child) {
    (void) parent;
    (void) child;
}

static inline void *layer_get_data(const Layer *layer) {
    return (void *) layer;
}

static inline GRect layer_get_bounds(const Layer *layer) {
    (void) layer;
    return (GRect){.origin = {.x = 0, .y = 0}, .size = {.w = 144, .h = 168}}; // Dummy bounds
}

static inline void layer_mark_dirty(Layer *layer) { (void) layer; }
static inline void layer_destroy(Layer *layer) { (void) free(layer); }

// Custom fonts. The mock of a font is the id of its resource.
typedef uintptr_t ResHandle;
static int s_mock_loaded_font_count = 0;
static bool s_mock_font_load_fails = false;

static inline ResHandle resource_get_handle(uint32_t resource_id) { return resource_id; }

static inline GFont fonts_load_custom_font(ResHandle handle) {
    if (s_mock_font_load_fails) return NULL;
    s_mock_loaded_font_count++;
    return (GFont) handle;
}

static inline void fonts_unload_custom_font(GFont font) {
    (void) font;
    s_mock_loaded_font_count--;
}

// TextLayer mocks
typedef enum {
    GTextAlignmentLeft,
    GTextAlignmentCenter,
    GTextAlignmentRight,
} GTextAlignment;

typedef enum {
    GTextOverflowModeWordWrap,
} GTextOverflowMode;

typedef struct {
    char text[16];
    GFont font;
    GRect box;
} GraphicsDrawTextCall;

#define MAX_GRAPHICS_DRAW_TEXT_CALLS 32
static GraphicsDrawTextCall s_graphics_draw_text_calls[MAX_GRAPHICS_DRAW_TEXT_CALLS];
static int s_graphics_draw_text_call_count = 0;

static inline void graphics_context_set_text_color(GContext *ctx, GColor color) {
    (void) ctx;
    (void) color;
}

static inline void graphics_draw_text(
    GContext *ctx, const char *text, GFont font, GRect box, GTextOverflowMode overflow_mode, GTextAlignment alignment,
    void *attributes
) {
    (void) ctx;
    (void) overflow_mode;
    (void) alignment;
    (void) attributes;
    if (s_graphics_draw_text_call_count >= MAX_GRAPHICS_DRAW_TEXT_CALLS) return;
    GraphicsDrawTextCall *call = &s_graphics_draw_text_calls[s_graphics_draw_text_call_count++];
    snprintf(call->text, sizeof(call->text), "%s", text);
    call->font = font;
    call->box = box;
}

typedef Layer TextLayer;

#define text_layer_get_layer(text_layer) (Layer *)(text_layer)
#define bitmap_layer_get_layer(bitmap_layer) (Layer *)(bitmap_layer)

static inline TextLayer *text_layer_create(GRect bounds) {
    return (TextLayer *) layer_create(bounds);
}

static inline void text_layer_set_background_color(TextLayer *layer, GColor color) {
    (void) layer;
    (void) color;
}

static inline void text_layer_set_text_color(TextLayer *layer, GColor color) {
    (void) layer;
    (void) color;
}

static inline void text_layer_set_font(TextLayer *layer, GFont font) {
    (void) layer;
    (void) font;
}

static inline void text_layer_set_text_alignment(TextLayer *layer, GTextAlignment alignment) {
    (void) layer;
    (void) alignment;
}

static inline void text_layer_destroy(TextLayer *layer) { free(layer); }


// --- Stateful Mocks for Persistent Storage ---
typedef int32_t status_t;

//! Status codes. See \ref status_t
typedef enum StatusCode {
    //! Operation completed successfully.
    S_SUCCESS = 0,
    E_ERROR = -1,
    E_UNKNOWN = -2,
    E_INTERNAL = -3,
    E_INVALID_ARGUMENT = -4,
    E_OUT_OF_MEMORY = -5,
    E_OUT_OF_STORAGE = -6,
    E_OUT_OF_RESOURCES = -7,
    E_RANGE = -8,
    E_DOES_NOT_EXIST = -9,
    E_INVALID_OPERATION = -10,
    E_BUSY = -11,
    E_AGAIN = -12,
    S_TRUE = 1,
    S_FALSE = 0,
    S_NO_MORE_ITEMS = 2,
    S_NO_ACTION_REQUIRED = 3,
} StatusCode;

// The state of our mock storage
#define MAX_MOCK_STORAGE_ENTRIES 64

typedef struct {
    uint32_t key;
    char data[512]; // Buffer for test data, but limit is enforced in write
    size_t size;
    bool exists;
} MockStorageEntry;

typedef struct {
    MockStorageEntry entries[MAX_MOCK_STORAGE_ENTRIES];
} MockStorage;

static MockStorage global_mock_storage;

// Test helper functions to manipulate the mock storage
static inline void mock_storage_reset() {
    memset(&global_mock_storage, 0, sizeof(MockStorage));
}

static inline MockStorageEntry *find_entry(uint32_t key, bool create_if_missing) {
    for (int i = 0; i < MAX_MOCK_STORAGE_ENTRIES; i++) {
        if (global_mock_storage.entries[i].exists && global_mock_storage.entries[i].key == key) {
            return &global_mock_storage.entries[i];
        }
    }
    if (create_if_missing) {
        for (int i = 0; i < MAX_MOCK_STORAGE_ENTRIES; i++) {
            if (!global_mock_storage.entries[i].exists) {
                global_mock_storage.entries[i].key = key;
                global_mock_storage.entries[i].exists = true;
                return &global_mock_storage.entries[i];
            }
        }
    }
    return NULL;
}

static inline void mock_storage_set_version(int version) {
    MockStorageEntry *entry = find_entry(2, true); // PERSIST_KEY_SETTINGS_VERSION
    if (entry) {
        memcpy(entry->data, &version, sizeof(int));
        entry->size = sizeof(int);
    }
}

static inline int mock_storage_get_version() {
    MockStorageEntry *entry = find_entry(2, false);
    if (entry && entry->size == sizeof(int)) {
        int val;
        memcpy(&val, entry->data, sizeof(int));
        return val;
    }
    return 0;
}

static inline void mock_storage_set_data(void *data, size_t size) {
    MockStorageEntry *entry = find_entry(1, true); // PERSIST_KEY_SETTINGS
    if (entry) {
        memcpy(entry->data, data, size);
        entry->size = size;
    }
}

// The mock implementations of the Pebble SDK functions
static inline bool persist_exists(const uint32_t key) {
    return find_entry(key, false) != NULL;
}

static inline status_t persist_delete(const uint32_t key) {
    MockStorageEntry *entry = find_entry(key, false);
    if (entry) {
        entry->exists = false;
        return S_TRUE;
    }
    return S_FALSE;
}

static inline int persist_write_string(const uint32_t key, const char *buffer) {
    size_t size = strlen(buffer) + 1;
    if (size > 256) return E_OUT_OF_RESOURCES;
    MockStorageEntry *entry = find_entry(key, true);
    if (entry) {
        memcpy(entry->data, buffer, size);
        entry->size = size;
        return (int) size;
    }
    return 0;
}

static inline int persist_read_string(const uint32_t key, char *buffer, const size_t size) {
    MockStorageEntry *entry = find_entry(key, false);
    if (entry) {
        size_t to_copy = size < entry->size ? size : entry->size;
        memcpy(buffer, entry->data, to_copy);
        if (to_copy > 0) {
            buffer[to_copy - 1] = '\0';
        }
        return (int) to_copy;
    }
    return 0;
}

static inline int persist_read_int(const uint32_t key) {
    MockStorageEntry *entry = find_entry(key, false);
    if (entry && entry->size == sizeof(int32_t)) {
        int32_t val;
        memcpy(&val, entry->data, sizeof(int32_t));
        return val;
    }
    return 0;
}

static inline int persist_read_data(const uint32_t key, void *buffer, const size_t size) {
    MockStorageEntry *entry = find_entry(key, false);
    if (entry) {
        size_t to_copy = size < entry->size ? size : entry->size;
        memcpy(buffer, entry->data, to_copy);
        return (int) to_copy;
    }
    return 0;
}

static inline int persist_write_data(const uint32_t key, const void *data, const size_t size) {
    if (size > 256) return E_OUT_OF_RESOURCES; // Simulate Pebble limit!
    MockStorageEntry *entry = find_entry(key, true);
    if (entry) {
        memcpy(entry->data, data, size);
        entry->size = size;
        return (int) size;
    }
    return 0;
}

static inline status_t persist_write_int(const uint32_t key, const int32_t value) {
    MockStorageEntry *entry = find_entry(key, true);
    if (entry) {
        memcpy(entry->data, &value, sizeof(int32_t));
        entry->size = sizeof(int32_t);
        return S_SUCCESS;
    }
    return E_INTERNAL;
}

// --- End of Storage Mocks ---


// AppMessage mocks
typedef int AppMessageResult;
#define APP_MSG_OK 0
#define APP_MSG_INTERNAL_ERROR 1
#define APP_MSG_SEND_TIMEOUT 2
#define APP_MSG_BUSY 64

typedef struct Tuple {
    uint32_t key;
    uint8_t type;
    uint16_t length;

    struct {
        int32_t int32;
        char cstring[512]; // Larger buffer for forecast strings
    } value[1]; // Use array of size 1 to allow tuple->value->field access
} Tuple;

#define TUPLE_CSTRING 1
#define TUPLE_INT 2

typedef struct DictionaryIterator DictionaryIterator; // Opaque type

#define MAX_TUPLES 100
static Tuple s_mock_tuples[MAX_TUPLES];
static int s_mock_tuple_count = 0;
static int s_mock_dict_iter_index = 0;

static inline Tuple *dict_read_first(DictionaryIterator *iter) {
    (void)iter;
    s_mock_dict_iter_index = 0;
    if (s_mock_tuple_count > 0) {
        return &s_mock_tuples[0];
    }
    return NULL;
}

static inline Tuple *dict_read_next(DictionaryIterator *iter) {
    (void)iter;
    s_mock_dict_iter_index++;
    if (s_mock_dict_iter_index < s_mock_tuple_count) {
        return &s_mock_tuples[s_mock_dict_iter_index];
    }
    return NULL;
}

typedef Tuple *(*DictFindFunc)(const DictionaryIterator *, uint32_t);

static DictFindFunc s_dict_find_func = NULL;

static inline Tuple *dict_find(const DictionaryIterator *iter, uint32_t key) {
    if (s_dict_find_func) return s_dict_find_func(iter, key);
    return NULL;
}

// If s_mock_outbox_tracks_in_flight is set, the outbox is busy after a send until mock_outbox_complete() is called, like
// on a real watch.
#define MAX_MOCK_OUTBOX_KEYS 16
static uint32_t s_mock_outbox_keys[MAX_MOCK_OUTBOX_KEYS]; // keys of the last started message
static int s_mock_outbox_key_count = 0;
static bool s_mock_outbox_tracks_in_flight = false;
static bool s_mock_outbox_in_flight = false;

static AppMessageResult s_mock_app_message_outbox_begin_result = APP_MSG_OK;
static inline AppMessageResult app_message_outbox_begin(DictionaryIterator **iter) {
    AppMessageResult result = s_mock_outbox_in_flight ? APP_MSG_BUSY : s_mock_app_message_outbox_begin_result;
    if (iter) *iter = result == APP_MSG_OK ? (DictionaryIterator *) 1 : NULL;
    if (result == APP_MSG_OK) s_mock_outbox_key_count = 0;
    return result;
}

static inline void mock_outbox_add_key(uint32_t key) {
    if (s_mock_outbox_key_count < MAX_MOCK_OUTBOX_KEYS) s_mock_outbox_keys[s_mock_outbox_key_count++] = key;
}

static inline bool mock_outbox_has_key(uint32_t key) {
    for (int i = 0; i < s_mock_outbox_key_count; i++) {
        if (s_mock_outbox_keys[i] == key) return true;
    }
    return false;
}

static inline void dict_write_int(DictionaryIterator *iter, uint32_t key, const void *value, size_t size, bool signed_val) {
    (void) iter;
    (void) value; (void) size; (void) signed_val;
    mock_outbox_add_key(key);
}

static inline void dict_write_uint8(DictionaryIterator *iter, uint32_t key, uint8_t value) {
    (void) iter; (void) value;
    mock_outbox_add_key(key);
}

static inline void dict_write_end(DictionaryIterator *iter) {
    (void) iter;
}

static int s_app_message_outbox_send_count = 0;
static AppMessageResult s_mock_app_message_outbox_send_result = APP_MSG_OK;

// Sending can fail at any time, so the watch code has to check the result
__attribute__((warn_unused_result))
static inline AppMessageResult app_message_outbox_send() {
    s_app_message_outbox_send_count++;
    if (s_mock_outbox_tracks_in_flight && s_mock_app_message_outbox_send_result == APP_MSG_OK) {
        s_mock_outbox_in_flight = true;
    }
    return s_mock_app_message_outbox_send_result;
}

// Tick Timer Service mocks
typedef enum {
    SECOND_UNIT = 1 << 0,
    MINUTE_UNIT = 1 << 1,
    HOUR_UNIT = 1 << 2,
    DAY_UNIT = 1 << 3,
    MONTH_UNIT = 1 << 4,
    YEAR_UNIT = 1 << 5
} TimeUnits;

typedef void (*TickHandler)(struct tm *tick_time, TimeUnits units_changed);

static TickHandler s_tick_handler = NULL;
static TimeUnits s_tick_units = 0;

static inline void tick_timer_service_subscribe(TimeUnits tick_units, TickHandler handler) {
    s_tick_handler = handler;
    s_tick_units = tick_units;
}

static inline void tick_timer_service_unsubscribe() {
    s_tick_handler = NULL;
    s_tick_units = 0;
}

// Connection Service mocks
typedef void (*PebbleAppConnectionHandler)(bool connected);

typedef struct {
    PebbleAppConnectionHandler pebble_app_connection_handler;
    void *pebblekit_connection_handler; // unused in this project
} ConnectionHandlers;

static PebbleAppConnectionHandler s_connection_handler = NULL;
static bool s_mock_connected = true;

static inline bool connection_service_peek_pebble_app_connection() {
    return s_mock_connected;
}

static inline void connection_service_subscribe(ConnectionHandlers handlers) {
    s_connection_handler = handlers.pebble_app_connection_handler;
}

static inline void connection_service_unsubscribe() {
    s_connection_handler = NULL;
}

// Battery mocks
typedef struct BatteryChargeState {
    uint8_t charge_percent;
    bool is_charging;
    bool is_plugged;
} BatteryChargeState;

typedef void (*BatteryHandler)(BatteryChargeState charge);

static BatteryHandler s_battery_handler = NULL;
static BatteryChargeState s_battery_state = {100, false, false};

static inline void battery_state_service_subscribe(BatteryHandler handler) {
    s_battery_handler = handler;
}

static inline void battery_state_service_unsubscribe() {
    s_battery_handler = NULL;
}

static inline BatteryChargeState battery_state_service_peek() {
    return s_battery_state;
}

// Health mocks
#define PBL_HEALTH 1

typedef enum {
    HealthEventSignificantUpdate,
    HealthEventMovementUpdate,
    HealthEventSleepUpdate,
    HealthEventHeartRateUpdate,
    HealthEventMetricAlert
} HealthEventType;

typedef enum {
    HealthMetricHeartRateBPM,
    HealthMetricStepCount
} HealthMetric;

typedef void (*HealthEventHandler)(HealthEventType event, void *context);

static HealthEventHandler s_health_handler = NULL;
static int s_mock_step_count = 0;
static int s_mock_heart_rate = 0;
static bool s_mock_health_subscribe_success = true;
static inline bool health_service_events_subscribe(HealthEventHandler handler, void *context) {
    if (s_mock_health_subscribe_success) {
        s_health_handler = handler;
        return true;
    }
    return false;
}

static inline void health_service_events_unsubscribe() {
    s_health_handler = NULL;
}

static inline int health_service_peek_current_value(HealthMetric metric) {
    if (metric == HealthMetricHeartRateBPM) return s_mock_heart_rate;
    // Like in the SDK: metrics that accumulate over time (e.g. the step count) have no current value
    return 0;
}

typedef uint32_t HealthActivityMask;

typedef enum {
    HealthActivityNone = 0,
    HealthActivitySleep = 1 << 0,
    HealthActivityRestfulSleep = 1 << 1,
    HealthActivityWalk = 1 << 2,
    HealthActivityRun = 1 << 3,
    HealthActivityOpenWorkout = 1 << 4,
} HealthActivity;

static HealthActivityMask s_mock_activities = HealthActivityNone;
static inline HealthActivityMask health_service_peek_current_activities(void) { return s_mock_activities; }

static inline int health_service_sum_today(HealthMetric metric) {
    if (metric == HealthMetricStepCount) return s_mock_step_count;
    return 0;
}

typedef void (*AppMessageInboxReceived)(DictionaryIterator *iterator, void *context);
typedef void (*AppMessageInboxDropped)(AppMessageResult reason, void *context);
typedef void (*AppMessageOutboxFailed)(DictionaryIterator *iterator, AppMessageResult reason, void *context);
typedef void (*AppMessageOutboxSent)(DictionaryIterator *iterator, void *context);

static inline void app_message_register_inbox_received(AppMessageInboxReceived handler) { (void) handler; }
static inline void app_message_register_inbox_dropped(AppMessageInboxDropped handler) { (void) handler; }
static AppMessageOutboxFailed s_mock_outbox_failed_handler = NULL;
static AppMessageOutboxSent s_mock_outbox_sent_handler = NULL;
static inline void app_message_register_outbox_failed(AppMessageOutboxFailed handler) { s_mock_outbox_failed_handler = handler; }
static inline void app_message_register_outbox_sent(AppMessageOutboxSent handler) { s_mock_outbox_sent_handler = handler; }

// Finish the message in flight: the phone acknowledged it (APP_MSG_OK), or sending failed with the given result
static inline void mock_outbox_complete(AppMessageResult result) {
    s_mock_outbox_in_flight = false;
    if (result == APP_MSG_OK) {
        if (s_mock_outbox_sent_handler) s_mock_outbox_sent_handler(NULL, NULL);
    } else if (s_mock_outbox_failed_handler) {
        s_mock_outbox_failed_handler(NULL, result, NULL);
    }
}

static uint32_t s_mock_inbox_size = 0;
static inline AppMessageResult app_message_open(uint32_t inbox_size, uint32_t outbox_size) {
    (void) outbox_size;
    s_mock_inbox_size = inbox_size;
    return APP_MSG_OK;
}

// AppTimer mocks
typedef void AppTimer;
typedef void (*AppTimerCallback)(void *data);

static int s_mock_active_timer_count = 0;
static AppTimerCallback s_mock_timer_callback = NULL; // callback of the last registered timer
static uint32_t s_mock_timer_timeout_ms = 0;

static inline AppTimer *app_timer_register(uint32_t timeout_ms, AppTimerCallback callback, void *data) {
    (void) data;
    s_mock_active_timer_count++;
    s_mock_timer_callback = callback;
    s_mock_timer_timeout_ms = timeout_ms;
    return (AppTimer *) 1; // Return a dummy non-NULL timer
}

static inline bool app_timer_cancel(AppTimer *timer) {
    (void) timer;
    s_mock_active_timer_count--;
    return true;
}

static inline void mock_timer_fire() {
    s_mock_active_timer_count--;
    s_mock_timer_callback(NULL);
}

static inline void layer_set_clips(Layer *layer, bool clips) { (void) layer; (void) clips; }

// AccelTapService mocks
typedef enum { ACCEL_AXIS_X = 0, ACCEL_AXIS_Y = 1, ACCEL_AXIS_Z = 2 } AccelAxisType;
typedef void (*AccelTapHandler)(AccelAxisType axis, int32_t direction);
static AccelTapHandler s_mock_tap_handler = NULL;
static inline void accel_tap_service_subscribe(AccelTapHandler handler) { s_mock_tap_handler = handler; }
static inline void accel_tap_service_unsubscribe(void) { s_mock_tap_handler = NULL; }

// Graphics mocks for pixel_matrix_drawer and graph_utils
typedef uint8_t GCorners;
#define GCornerNone 0

// --- Mocks for graphics_fill_rect ---
#define MAX_GRAPHICS_FILL_RECT_CALLS 2000

typedef struct {
    GRect rect;
    uint16_t corner_radius;
    GCorners corners;
    GColor fill_color;
} GraphicsFillRectCall;

static GraphicsFillRectCall s_graphics_fill_rect_calls[MAX_GRAPHICS_FILL_RECT_CALLS];
static int s_graphics_fill_rect_call_count = 0;
static GColor s_current_fill_color = {.argb = 0};

static inline void graphics_context_set_fill_color(GContext *ctx, GColor color) {
    (void) ctx;
    s_current_fill_color = color;
}

static inline void graphics_fill_rect(GContext *ctx, GRect rect, uint16_t corner_radius, GCorners corners) {
    (void) ctx;
    if (s_graphics_fill_rect_call_count < MAX_GRAPHICS_FILL_RECT_CALLS) {
        s_graphics_fill_rect_calls[s_graphics_fill_rect_call_count++] = (GraphicsFillRectCall){
            .rect = rect, .corner_radius = corner_radius, .corners = corners, .fill_color = s_current_fill_color
        };
    }
}

static inline void graphics_draw_rect(GContext *ctx, GRect rect) {
    (void) ctx; (void) rect;
}

static inline void reset_graphics_fill_rect_calls() {
    s_graphics_fill_rect_call_count = 0;
    s_current_fill_color = (GColor){.argb = 0};
}

static inline GraphicsFillRectCall *get_graphics_fill_rect_calls() { return s_graphics_fill_rect_calls; }
static inline int get_graphics_fill_rect_call_count() { return s_graphics_fill_rect_call_count; }

// --- Mocks for graphics_draw_line ---
#define MAX_GRAPHICS_DRAW_LINE_CALLS 2000

typedef struct {
    GPoint p0;
    GPoint p1;
    GColor stroke_color;
} GraphicsDrawLineCall;

static GraphicsDrawLineCall s_graphics_draw_line_calls[MAX_GRAPHICS_DRAW_LINE_CALLS];
static int s_graphics_draw_line_call_count = 0;
static GColor s_current_stroke_color = {.argb = 0};

static inline void graphics_context_set_stroke_color(GContext *ctx, GColor color) {
    (void) ctx;
    s_current_stroke_color = color;
}

static inline void graphics_draw_line(GContext *ctx, GPoint p0, GPoint p1) {
    (void) ctx;
    if (s_graphics_draw_line_call_count < MAX_GRAPHICS_DRAW_LINE_CALLS) {
        s_graphics_draw_line_calls[s_graphics_draw_line_call_count++] = (GraphicsDrawLineCall){
            .p0 = p0, .p1 = p1, .stroke_color = s_current_stroke_color
        };
    }
}

static inline void reset_graphics_draw_line_calls() {
    s_graphics_draw_line_call_count = 0;
    s_current_stroke_color = (GColor){.argb = 0};
}

static inline GraphicsDrawLineCall *get_graphics_draw_line_calls() { return s_graphics_draw_line_calls; }
static inline int get_graphics_draw_line_call_count() { return s_graphics_draw_line_call_count; }

// Animation mocks
typedef void Animation;
typedef uint32_t AnimationProgress;
#define ANIMATION_NORMALIZED_MAX 65535
#define ANIMATION_DURATION_INFINITE UINT32_MAX
#define ANIMATION_PLAY_COUNT_INFINITE UINT32_MAX

typedef enum {
    AnimationCurveLinear,
    AnimationCurveEaseIn,
    AnimationCurveEaseOut,
    AnimationCurveEaseInOut,
} AnimationCurve;

typedef void (*AnimationUpdateImplementation)(Animation *animation, const AnimationProgress progress);

typedef void (*AnimationTeardownImplementation)(Animation *animation);

typedef struct {
    AnimationUpdateImplementation update;
    AnimationTeardownImplementation teardown;
} AnimationImplementation;

// Like in the SDK, animations are handles: unscheduling an animation destroys it automatically, and destroying one
// also unschedules it. Only a single animation can exist at a time in this mock.
static uintptr_t s_mock_animation_last_handle = 0;
static bool s_mock_animation_exists = false;
static uint32_t s_mock_animation_play_count = 1;
static uint32_t s_mock_animation_delay_ms = 0;
static const AnimationImplementation *s_mock_animation_implementation = NULL;
static int s_mock_animation_invalid_destroy_count = 0;

static inline bool mock_animation_is_valid(const Animation *animation) {
    return s_mock_animation_exists && (uintptr_t) animation == s_mock_animation_last_handle;
}

static inline void mock_animation_reset() {
    s_mock_animation_exists = false;
    s_mock_animation_play_count = 1;
    s_mock_animation_invalid_destroy_count = 0;
}

static inline Animation *animation_create() {
    s_mock_animation_exists = true;
    s_mock_animation_play_count = 1;
    s_mock_animation_delay_ms = 0;
    s_mock_animation_implementation = NULL;
    return (Animation *) ++s_mock_animation_last_handle;
}

static inline bool animation_destroy(Animation *animation) {
    if (!mock_animation_is_valid(animation)) {
        s_mock_animation_invalid_destroy_count++;
        return false;
    }
    s_mock_animation_exists = false;
    return true;
}

static inline void animation_set_duration(Animation *animation, uint32_t duration_ms) { (void)animation; (void)duration_ms; }
static inline void animation_set_delay(Animation *animation, uint32_t delay_ms) { (void)animation; s_mock_animation_delay_ms = delay_ms; }
static inline void animation_set_curve(Animation *animation, AnimationCurve curve) { (void)animation; (void)curve; }
static inline void animation_set_implementation(Animation *animation, const AnimationImplementation *implementation) { (void)animation; s_mock_animation_implementation = implementation; }
static inline void animation_set_play_count(Animation *animation, uint32_t play_count) { (void)animation; s_mock_animation_play_count = play_count; }
static inline void animation_schedule(Animation *animation) { (void)animation; }
static inline bool animation_unschedule(Animation *animation) {
    if (!mock_animation_is_valid(animation)) return false;
    s_mock_animation_exists = false;
    if (s_mock_animation_implementation && s_mock_animation_implementation->teardown) {
        s_mock_animation_implementation->teardown(animation);
    }
    return true;
}

// AppFocusService mocks
typedef void (*AppFocusHandler)(bool in_focus);
typedef struct {
    AppFocusHandler will_focus;
    AppFocusHandler did_focus;
} AppFocusHandlers;
static AppFocusHandlers s_mock_focus_handlers;
static inline void app_focus_service_subscribe_handlers(AppFocusHandlers handlers) { s_mock_focus_handlers = handlers; }
static inline void app_focus_service_unsubscribe() { s_mock_focus_handlers = (AppFocusHandlers) {0}; }

// Clock mocks
static bool s_clock_is_24h_style = true;
static inline bool clock_is_24h_style() { return s_clock_is_24h_style; }

// Window mocks
typedef void Window;
static inline Window *window_create() { return (Window *)malloc(1); }
static inline void window_destroy(Window *window) { free(window); }
static inline Layer *window_get_root_layer(const Window *window) { return (Layer *)window; }
static inline void window_stack_push(Window *window, bool animated) { (void)window; (void)animated; }
typedef struct {
    void (*load)(Window *window);
    void (*unload)(Window *window);
    void (*appear)(Window *window);
    void (*disappear)(Window *window);
} WindowHandlers;
static inline void window_set_window_handlers(Window *window, WindowHandlers handlers) { (void)window; (void)handlers; }

// App lifecycle mocks
static inline void app_event_loop() {}
static inline void light_enable(bool enable) { (void)enable; }
static inline void light_enable_interaction(void) {}

// Frame buffer mocks: a small screen, whose first and last row can have no pixels at the sides like on round watches
typedef void GBitmap;
typedef struct {
    uint8_t *data;
    int16_t min_x;
    int16_t max_x;
} GBitmapDataRowInfo;

static uint8_t s_mock_frame_buffer[32][32];
static GSize s_mock_frame_size = {32, 32};
static int s_mock_frame_corner = 0;

static inline GBitmap *graphics_capture_frame_buffer(GContext *ctx) { (void)ctx; return s_mock_frame_buffer; }
static inline bool graphics_release_frame_buffer(GContext *ctx, GBitmap *buffer) { (void)ctx; (void)buffer; return true; }
static inline GRect gbitmap_get_bounds(const GBitmap *bitmap) {
    (void)bitmap;
    return (GRect){.origin = {0, 0}, .size = s_mock_frame_size};
}
static inline GBitmapDataRowInfo gbitmap_get_data_row_info(const GBitmap *bitmap, uint16_t y) {
    (void)bitmap;
    const int corner = y == 0 || y == s_mock_frame_size.h - 1 ? s_mock_frame_corner : 0;
    return (GBitmapDataRowInfo){
        .data = s_mock_frame_buffer[y], .min_x = corner, .max_x = s_mock_frame_size.w - 1 - corner
    };
}

// One byte per pixel on color watches, one bit on the others
static inline void mock_frame_buffer_set(int x, int y) {
#if defined(PBL_COLOR)
    s_mock_frame_buffer[y][x] = 0xFF;
#else
    s_mock_frame_buffer[y][x / 8] |= 1 << (x % 8);
#endif
}
static inline bool mock_frame_buffer_get(int x, int y) {
#if defined(PBL_COLOR)
    return s_mock_frame_buffer[y][x] != 0;
#else
    return s_mock_frame_buffer[y][x / 8] & (1 << (x % 8));
#endif
}

static inline GRect layer_convert_rect_to_screen(const Layer *layer, GRect rect) { (void)layer; return rect; }

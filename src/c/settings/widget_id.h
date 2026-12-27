#pragma once

// All available widget types. Order here does NOT imply display order.
typedef enum WidgetId {
    WIDGET_WEATHER = 0,
    WIDGET_DATE = 1,
    WIDGET_TIME = 2,
    WIDGET_STEPCOUNT = 3,
    WIDGET_BATTERY_BAR = 4,
    WIDGET_HEARTRATE = 5,
    WIDGET_WEATHER_FORECAST = 6,
    WIDGET_COMPLICATION = 7,
    WIDGET_STEPS_OR_HEARTRATE = 8, // steps, but the heart rate during an activity
    WIDGET_COUNT
} WidgetId;

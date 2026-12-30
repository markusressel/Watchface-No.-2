#pragma once

#include <stdbool.h>

// Keeps the backlight on, or returns it to the normal behavior. The phone has to repeat the request every
// BACKLIGHT_TIMEOUT_MS, so the light can't stay on if the connection is lost.
#define BACKLIGHT_TIMEOUT_MS (60 * 1000)

void backlight_keep_on(bool on);

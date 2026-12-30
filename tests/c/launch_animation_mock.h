#pragma once

// Mock of launch_animation.h for the tests of the code that fills up
#include "../../src/c/ui/launch_animation.h"

static int s_mock_filled_percent = 100;

int launch_animation_fill(const int value) { return value * s_mock_filled_percent / 100; }

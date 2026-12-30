#pragma once
#include "clay_settings.h"

// The rings of dots along the rim of a round screen, see ClaySettings.DotRings. All other screens have none.

// Returns the number of rings that are not turned off
int dot_rings_count();

bool dot_rings_contain(DotRingContent content);

// Returns when the seconds are shown. A ring for the seconds replaces the line below the time, and shows them after a
// movement if the setting would never show them.
SecondsMode dot_rings_get_seconds_mode();

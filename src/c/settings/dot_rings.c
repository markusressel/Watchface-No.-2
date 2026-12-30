#include "dot_rings.h"

int dot_rings_count() {
    int count = 0;
#if defined(PBL_ROUND)
    for (int i = 0; i < DOT_RING_MAX_COUNT; i++) {
        if (clay_get_settings()->DotRings[i] != DOT_RING_OFF) count++;
    }
#endif
    return count;
}

bool dot_rings_contain(const DotRingContent content) {
#if defined(PBL_ROUND)
    for (int i = 0; i < DOT_RING_MAX_COUNT; i++) {
        if (clay_get_settings()->DotRings[i] == content) return true;
    }
#else
    (void) content;
#endif
    return false;
}

SecondsMode dot_rings_get_seconds_mode() {
    const SecondsMode mode = clay_get_settings()->ShowSeconds;
    return mode == SECONDS_OFF && dot_rings_contain(DOT_RING_SECONDS) ? SECONDS_ON_MOVEMENT : mode;
}

#pragma once
#include <stdint.h>

// All timings use subtraction so the millis() wrap at ~49 days is harmless.
struct RefreshPolicy {
    static constexpr uint32_t minimum_ms = 35000;
    static constexpr uint32_t periodic_ms = 300000;
    bool drawn = false;
    bool dirty = true;
    bool urgent = false;
    uint32_t last = 0;
    bool due(uint32_t now, bool busy) const {
        if (busy)
            return false;
        if (!drawn)
            return true;
        const uint32_t age = now - last;
        return dirty && age >= minimum_ms && (urgent || age >= periodic_ms);
    }
    void update_dirty(bool changed) {
        dirty = !drawn || changed;
        if (!dirty)
            urgent = false;
    }
    void request_soon() {
        dirty = true;
        urgent = true;
    }
    void committed(uint32_t now) {
        drawn = true;
        dirty = false;
        urgent = false;
        last = now;
    }
};

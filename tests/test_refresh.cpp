#include "../main/refresh_policy.h"
#include <assert.h>
#include <stdio.h>

int main() {
    RefreshPolicy p;
    assert(!p.due(0, true, true));
    assert(p.due(0, false, false));
    p.committed(0);
    // Frequent catch counters and battery changes must not bypass five minutes.
    p.dirty = true;
    assert(!p.due(34999, false, true));
    assert(!p.due(35000, false, true));
    assert(!p.due(60000, false, true));
    assert(!p.due(299999, false, true));
    assert(!p.due(300000, true, true));
    assert(p.due(300000, false, true));
    // Status changes and buttons can redraw sooner, respecting panel spacing.
    p.request_soon();
    assert(!p.due(34999, false, true));
    assert(!p.due(35000, true, true));
    assert(p.due(35000, false, false));
    p.committed(35000);
    assert(!p.dirty && !p.urgent);
    assert(!p.due(334999, false, true));
    assert(p.due(335000, false, true));
    assert(!p.due(335000, false, false));
    // Routine changes still get a five-minute refresh while disconnected.
    p.dirty = true;
    assert(!p.due(334999, false, false));
    assert(p.due(335000, false, false));
    // Button requests during a busy refresh remain pending until committed.
    p.request_soon();
    assert(!p.due(70000, true, false));
    assert(p.due(70000, false, false));
    p.committed(UINT32_MAX - 1000);
    p.dirty = true;
    assert(!p.due(1000, false, true));
    assert(!p.due(298998, false, true));
    assert(p.due(298999, false, true));
    p.request_soon();
    assert(!p.due(33998, false, false));
    assert(p.due(33999, false, false));
    puts("Five-minute routine refresh, urgent changes, busy panel, idle behavior and timer wrap passed");
}

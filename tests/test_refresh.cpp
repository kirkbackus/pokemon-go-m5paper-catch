#include "../main/refresh_policy.h"
#include <assert.h>
#include <stdio.h>

static void test_first_frame_and_unchanged_screen() {
    RefreshPolicy p;
    p.update_dirty(false);
    assert(!p.due(0, true));
    assert(p.due(0, false));
    p.committed(0);
    assert(!p.due(300000, false));
    assert(!p.due(600000, false));
    // A repeated button/status request must not force an identical frame.
    p.request_soon();
    p.update_dirty(false);
    assert(!p.urgent && !p.dirty && p.last == 0);
    assert(!p.due(600000, false));
}
static void test_changed_content_and_refresh_spacing() {
    RefreshPolicy p;
    p.committed(0);
    // Frequent catch counters and battery changes must not bypass five minutes.
    p.update_dirty(true);
    assert(!p.due(34999, false));
    assert(!p.due(35000, false));
    assert(!p.due(60000, false));
    assert(!p.due(299999, false));
    assert(!p.due(300000, true));
    assert(p.due(300000, false));
    // Status changes and buttons can redraw sooner, respecting panel spacing.
    p.request_soon();
    assert(!p.due(34999, false));
    assert(!p.due(35000, true));
    assert(p.due(35000, false));
    p.committed(35000);
    assert(!p.dirty && !p.urgent);
    assert(!p.due(335000, false));
    p.update_dirty(true);
    assert(!p.due(334999, false));
    assert(p.due(335000, false));
    // Button requests during a busy refresh remain pending until committed.
    p.request_soon();
    assert(!p.due(70000, true));
    assert(p.due(70000, false));
}
static void test_changes_that_revert_and_long_idle() {
    RefreshPolicy p;
    p.committed(0);
    p.request_soon();
    p.update_dirty(true);
    assert(!p.due(34999, false));
    p.update_dirty(false);
    assert(!p.due(35000, false));
    assert(!p.due(900000, false));
    assert(p.last == 0); // Skipping a frame must not postpone the next real change.
    p.update_dirty(true);
    assert(p.due(900001, false));
    assert(!p.due(900001, true));
}
static void test_timer_wrap() {
    RefreshPolicy p;
    p.committed(UINT32_MAX - 1000);
    assert(!p.due(298999, false));
    p.update_dirty(true);
    assert(!p.due(1000, false));
    assert(!p.due(298998, false));
    assert(p.due(298999, false));
    p.request_soon();
    assert(!p.due(33998, false));
    assert(p.due(33999, false));
    p.update_dirty(false);
    assert(!p.due(33999, false));
}
int main() {
    test_first_frame_and_unchanged_screen();
    test_changed_content_and_refresh_spacing();
    test_changes_that_revert_and_long_idle();
    test_timer_wrap();
    puts("Changed-content refresh, identical-frame suppression, busy panel, spacing, and timer wrap passed");
}

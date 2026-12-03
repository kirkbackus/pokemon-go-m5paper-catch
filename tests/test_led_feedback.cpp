#include "../main/led_feedback.h"
#include <assert.h>
#include <stdio.h>

static void game(LedFeedback &led, uint32_t event, uint32_t now, uint16_t conn = 1) {
    led.note(DIAG_GAME_EVENT, conn, event, 0, now);
}
static void sent(LedFeedback &led, uint32_t now, uint16_t conn = 1, uint32_t error = 0) {
    led.note(DIAG_RESPONSE_SENT, conn, 1, error, now);
}
static void test_seen_patterns_and_repeated_prompts(void) {
    LedFeedback led;
    assert(!led.sample(0).target_active && !led.sample(0).action_active);
    game(led, PGP_EVENT_POKEMON_IN_RANGE, 100);
    assert(led.sample(100).target == LedFeedback::green);
    game(led, PGP_EVENT_POKEMON_IN_RANGE, 200);
    auto gap = led.sample(350);
    assert(gap.target_active && gap.target == 0); // The repeated prompt did not restart the flash.
    assert(led.sample(500).target == LedFeedback::green);
    assert(!led.sample(900).target_active);
    game(led, PGP_EVENT_POKESTOP_IN_RANGE, 1000);
    assert(led.sample(1000).target == LedFeedback::blue);
    game(led, PGP_EVENT_NEW_POKEMON_IN_RANGE, 1100);
    assert(led.sample(1100).target == LedFeedback::green);
}
static void test_queued_is_not_sent_and_fast_result_keeps_white(void) {
    LedFeedback led;
    game(led, PGP_EVENT_POKEMON_IN_RANGE, 0);
    led.note(DIAG_RESPONSE_REQUEST, 1, 1, 1000, 0);
    led.note(DIAG_RESPONSE_QUEUED, 1, 1, 1000, 0);
    assert(!led.sample(500).action_active);
    sent(led, 1000);
    game(led, PGP_EVENT_CAUGHT, 900); // An older callback cannot complete a later sent response.
    assert(led.sample(1000).action == LedFeedback::white);
    assert(led.sample(1000).action == LedFeedback::white);
    game(led, PGP_EVENT_CAUGHT, 1100);
    assert(led.sample(1349).action == LedFeedback::white);
    assert(led.sample(1350).action == LedFeedback::green);
    assert(!led.sample(3350).action_active);
}
static void test_outcomes_and_skipped_responses(void) {
    LedFeedback led;
    game(led, PGP_EVENT_FLED, 0);
    assert(led.sample(0).action == LedFeedback::red);
    game(led, PGP_EVENT_ITEMS_RECEIVED, 1000);
    assert(led.sample(1000).action == LedFeedback::blue);
    game(led, PGP_EVENT_BAG_FULL, 2000);
    assert(led.sample(2000).action == LedFeedback::amber);
    game(led, PGP_EVENT_BOX_FULL, 3000);
    assert(led.sample(3000).action == LedFeedback::amber);
    game(led, PGP_EVENT_BALLS_EMPTY, 4000);
    assert(led.sample(4000).action == LedFeedback::amber);
    sent(led, 5000, 1, 42);
    assert(led.sample(5000).action == LedFeedback::amber);
    game(led, PGP_EVENT_POKEMON_IN_RANGE, 6000);
    led.note(DIAG_RESPONSE_SKIPPED, 1, 1, DIAG_SKIP_OFF, 6000);
    auto skipped = led.sample(6000);
    assert(skipped.target == LedFeedback::green && skipped.action == LedFeedback::amber);
    led.note(DIAG_RESPONSE_CANCELED, 1, 1, 0, 7000);
    assert(led.sample(7000).action == LedFeedback::amber);
}
static void test_timeout_once_and_wraparound(void) {
    LedFeedback led;
    uint32_t start = UINT32_MAX - 5000;
    sent(led, start);
    assert(led.sample(start + 14999).action == LedFeedback::white);
    auto timeout = led.sample(start + 15000);
    assert(timeout.timeout && timeout.timeout_conn == 1 && timeout.timeout_kind == 1);
    assert(timeout.action == LedFeedback::amber);
    assert(!led.sample(start + 15001).timeout);
    assert(!led.sample(start + 17000).action_active);
    game(led, PGP_EVENT_CAUGHT, start + 18000);
    assert(led.sample(start + 18000).action == LedFeedback::green); // A late result is still shown.
}
static void test_connection_isolation_and_disconnect(void) {
    LedFeedback led;
    sent(led, 1000);
    game(led, PGP_EVENT_FLED, 1400, 2);
    assert(led.sample(1400).action == LedFeedback::white);
    game(led, PGP_EVENT_GAME_DISCONNECTED, 1500, 2);
    assert(led.sample(1500).action == LedFeedback::white);
    game(led, PGP_EVENT_GAME_DISCONNECTED, 1600);
    assert(!led.sample(1600).action_active);
    sent(led, 2000);
    led.note(DIAG_RESPONSE_CANCELED, 1, 1, 0, 2100);
    assert(led.sample(2100).action == LedFeedback::white); // Queue purge cannot undo a sent response.
    game(led, PGP_EVENT_CAUGHT, 2500);
    assert(led.sample(2500).action == LedFeedback::green);
    game(led, PGP_EVENT_POKESTOP_IN_RANGE, 2600);
    assert(led.sample(2899).action == LedFeedback::green);
    assert(!led.sample(2900).action_active);
    game(led, PGP_EVENT_GAME_DISCONNECTED, 3000);
    assert(!led.sample(3000).target_active);
    game(led, PGP_EVENT_POKESTOP_IN_RANGE, 4000, 2);
    game(led, PGP_EVENT_POKEMON_IN_RANGE, 3900);
    assert(led.sample(4000).target == LedFeedback::blue);
}
static void test_idle_and_transition_deadlines(void) {
    LedFeedback led;
    assert(led.sample(0).wait_ms == UINT32_MAX);
    game(led, PGP_EVENT_POKEMON_IN_RANGE, 0);
    assert(led.sample(0).wait_ms == 250);
    assert(led.sample(250).wait_ms == 150);
    assert(led.sample(400).wait_ms == 250);
    assert(led.sample(650).wait_ms == 150);
    assert(led.sample(800).wait_ms == UINT32_MAX);
    sent(led, 1000);
    assert(led.sample(1000).wait_ms == 15000);
    game(led, PGP_EVENT_CAUGHT, 1100);
    assert(led.sample(1100).wait_ms == 250);
    auto result = led.sample(1350);
    assert(result.action == LedFeedback::green && result.wait_ms == 2000);
    assert(led.sample(3350).wait_ms == UINT32_MAX);
}
static void test_event_driven_sampling_matches_continuous_sampling(uint32_t base) {
    struct Event {
        uint32_t at;
        uint16_t event, conn;
        uint32_t a, b;
    };
    const Event events[] = {
        {0, DIAG_GAME_EVENT, 1, PGP_EVENT_POKEMON_IN_RANGE, 0},
        {300, DIAG_RESPONSE_SENT, 1, 1, 0},
        {390, DIAG_GAME_EVENT, 1, PGP_EVENT_CAUGHT, 0},
        {1000, DIAG_GAME_EVENT, 2, PGP_EVENT_POKESTOP_IN_RANGE, 0},
        {1100, DIAG_RESPONSE_SENT, 2, 2, 0},
        {1200, DIAG_GAME_EVENT, 2, PGP_EVENT_ITEMS_RECEIVED, 0},
        {1500, DIAG_GAME_EVENT, 2, PGP_EVENT_POKEMON_IN_RANGE, 0},
        {1900, DIAG_GAME_EVENT, 2, PGP_EVENT_GAME_DISCONNECTED, 0},
        {4000, DIAG_RESPONSE_SENT, 1, 1, 0},
        {6000, DIAG_GAME_EVENT, 1, PGP_EVENT_POKEMON_IN_RANGE, 0},
        {21000, DIAG_GAME_EVENT, 1, PGP_EVENT_FLED, 0},
    };
    LedFeedback reference, scheduled;
    LedFeedback::Frame displayed;
    uint32_t wake_at = 0;
    size_t index = 0;
    unsigned continuous_timeouts = 0, scheduled_timeouts = 0;
    for (uint32_t elapsed = 0; elapsed <= 23001; ++elapsed) {
        bool notified = false;
        while (index < sizeof(events) / sizeof(events[0]) && events[index].at == elapsed) {
            const auto &event = events[index++];
            reference.note(event.event, event.conn, event.a, event.b, base + elapsed);
            scheduled.note(event.event, event.conn, event.a, event.b, base + elapsed);
            notified = true;
        }
        const auto expected = reference.sample(base + elapsed);
        continuous_timeouts += expected.timeout;
        if (notified || elapsed >= wake_at) {
            displayed = scheduled.sample(base + elapsed);
            scheduled_timeouts += displayed.timeout;
            assert(displayed.wait_ms > 0);
            wake_at = displayed.wait_ms == UINT32_MAX ? UINT32_MAX : elapsed + displayed.wait_ms;
        }
        assert(displayed.target_active == expected.target_active && displayed.target == expected.target);
        assert(displayed.action_active == expected.action_active && displayed.action == expected.action);
    }
    assert(continuous_timeouts == 1 && scheduled_timeouts == 1);
    assert(displayed.wait_ms == UINT32_MAX);
}
static void test_cooldown_blink_across_wrap() {
    const uint32_t base = UINT32_MAX - 2500;
    uint32_t wake_at = 0;
    bool displayed = false;
    for (uint32_t elapsed = 0; elapsed <= 5000; ++elapsed) {
        uint32_t now = base + elapsed;
        if (elapsed >= wake_at) {
            displayed = now % 2000 < 200;
            const uint32_t wait = LedFeedback::cooldown_blink_wait_ms(now);
            assert(wait > 0 && wait <= 1800);
            wake_at = elapsed + wait;
        }
        assert(displayed == (now % 2000 < 200));
    }
}
int main() {
    test_seen_patterns_and_repeated_prompts();
    test_queued_is_not_sent_and_fast_result_keeps_white();
    test_outcomes_and_skipped_responses();
    test_timeout_once_and_wraparound();
    test_connection_isolation_and_disconnect();
    test_idle_and_transition_deadlines();
    test_event_driven_sampling_matches_continuous_sampling(0);
    test_event_driven_sampling_matches_continuous_sampling(UINT32_MAX - 1000);
    test_cooldown_blink_across_wrap();
    puts("LED feedback: patterns, deadlines, event-driven sampling, connections, and timer wrap passed");
}

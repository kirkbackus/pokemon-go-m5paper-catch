// Unit tests for autobutton press scheduling (PC build)
// Each press fires at its own deadline; mocked esp_timer drives the real pgp_autobutton.c
#ifndef ESP_PLATFORM

#define PAPER_DIAG_TEST
#include "../paper_diag.h"
static struct {
    uint16_t event, conn;
    uint32_t a, b;
} diagnostic_events[4096];
static unsigned diagnostic_count;
void paper_diag_record(uint16_t event, uint16_t conn, uint32_t a, uint32_t b) {
    if (diagnostic_count < 4096) {
        diagnostic_events[diagnostic_count].event = event;
        diagnostic_events[diagnostic_count].conn = conn;
        diagnostic_events[diagnostic_count].a = a;
        diagnostic_events[diagnostic_count++].b = b;
    }
}
bool paper_diag_flush(uint32_t timeout_ms) {
    (void)timeout_ms;
    return true;
}

#include "../pgp_autobutton.c"

#include <assert.h>
#include "fixtures/led_patterns.h"
#include "../pgp_control.h"

// ---- mock esp_timer: a table of timers, run in due-time order by advance_to() ----
#define MAX_TIMERS 16
typedef struct {
    esp_timer_cb_t cb;
    void *arg;
    bool armed;
    int64_t due;
} mock_timer_t;
static mock_timer_t timers[MAX_TIMERS];
static int timer_count, start_fail;
static int64_t now_us;

esp_err_t esp_timer_create(const esp_timer_create_args_t *a, esp_timer_handle_t *out) {
    timers[timer_count].cb = a->callback;
    timers[timer_count].arg = a->arg;
    *out = &timers[timer_count++];
    return ESP_OK;
}
esp_err_t esp_timer_start_once(esp_timer_handle_t t, uint64_t us) {
    if (start_fail) {
        return ESP_FAIL;
    }
    ((mock_timer_t *)t)->armed = true;
    ((mock_timer_t *)t)->due = now_us + (int64_t)us;
    return ESP_OK;
}
esp_err_t esp_timer_stop(esp_timer_handle_t t) {
    ((mock_timer_t *)t)->armed = false;
    return ESP_OK;
}
esp_err_t esp_timer_delete(esp_timer_handle_t t) {
    (void)t;
    return ESP_OK;
}
int64_t esp_timer_get_time(void) { return now_us; }

static void advance_to(int64_t t_us) {
    for (;;) {
        int best = -1;
        for (int i = 0; i < timer_count; i++) {
            if (timers[i].armed && timers[i].due <= t_us && (best < 0 || timers[i].due < timers[best].due)) {
                best = i;
            }
        }
        if (best < 0) {
            break;
        }
        now_us = timers[best].due;
        timers[best].armed = false;
        timers[best].cb(timers[best].arg);
    }
    now_us = t_us;
}

// ---- mocks of what the callback calls ----
uint16_t led_button_handle_table[LED_BUTTON_LAST_IDX];
static int dead_conn = -1;
bool is_connection_active(uint16_t conn_id) { return (int)conn_id != dead_conn; }
static int fired[16], fired_n, send_fail;
static int64_t fired_at[16];
int esp_ble_gatts_send_indicate(esp_gatt_if_t gatts_if, uint16_t conn_id, uint16_t handle, uint16_t len,
                                uint8_t *value, bool need_confirm) {
    (void)gatts_if, (void)handle, (void)len, (void)value, (void)need_confirm;
    fired[fired_n] = conn_id;
    fired_at[fired_n++] = now_us;
    return send_fail ? ESP_FAIL : ESP_OK;
}

#define MS 1000
static void reset(void) {
    advance_to(now_us + 10000 * MS); // drain
    fired_n = 0;
    dead_conn = -1;
    start_fail = 0;
    send_fail = 0;
    diagnostic_count = 0;
    for (uint16_t i = 0; i < 16; ++i)
        autobutton_reset_connection(i);
}

static void test_presses_fire_at_own_deadlines(void) {
    assert(schedule_button_press(0, 0, 2500));
    assert(schedule_button_press(0, 1, 1000));
    int64_t t0 = now_us;
    advance_to(t0 + 3000 * MS);
    assert(fired_n == 2);
    assert(fired[0] == 1 && fired_at[0] == t0 + 1000 * MS);
    assert(fired[1] == 0 && fired_at[1] == t0 + 2500 * MS);
}

static void test_full_table_drops_press(void) {
    for (int i = 0; i < BUTTON_SLOTS; i++) {
        assert(schedule_button_press(0, 0, 1000));
    }
    assert(!schedule_button_press(0, 0, 1000));
    advance_to(now_us + 1000 * MS);
    assert(fired_n == BUTTON_SLOTS);
}

static void test_purge_cancels_only_that_connection(void) {
    assert(schedule_button_press(0, 0, 1000));
    assert(schedule_button_press(0, 1, 1000));
    purge_button_queue_for_connection(0);
    advance_to(now_us + 1000 * MS);
    assert(fired_n == 1 && fired[0] == 1);
    for (int i = 0; i < BUTTON_SLOTS; i++) {
        assert(schedule_button_press(0, 0, 1000)); // purged slot is reusable
    }
}

static void test_stale_callback_after_reuse_is_noop(void) {
    assert(schedule_button_press(0, 0, 1000));
    esp_timer_cb_t cb = timers[0].cb;
    void *arg = timers[0].arg;
    purge_button_queue_for_connection(0);
    assert(schedule_button_press(0, 1, 2000)); // reuses slot 0
    cb(arg);                                   // old timer fires late, before the new deadline
    assert(fired_n == 0);
    advance_to(now_us + 2000 * MS);
    assert(fired_n == 1 && fired[0] == 1);
}

static void test_inactive_connection_skipped(void) {
    assert(schedule_button_press(0, 3, 1000));
    dead_conn = 3;
    advance_to(now_us + 1000 * MS);
    assert(fired_n == 0);
}

static void test_timer_start_failure(void) {
    start_fail = 1;
    for (int i = 0; i < BUTTON_SLOTS + 1; i++) {
        assert(!schedule_button_press(0, 0, 1000)); // never leaks a slot
    }
    start_fail = 0;
    assert(schedule_button_press(0, 0, 1000));
}

// Exercise the real game packet parser together with the real scheduler.
static client_state_t clients[4];
client_state_t *get_client_state_entry(uint16_t conn_id) { return conn_id < 4 ? &clients[conn_id] : NULL; }
void increment_caught(uint16_t c) { (void)c; }
void increment_fled(uint16_t c) { (void)c; }
void increment_spin(uint16_t c) { (void)c; }
void increment_bag_full(uint16_t c) { (void)c; }
void increment_box_full(uint16_t c) { (void)c; }
void increment_balls_empty(uint16_t c) { (void)c; }
void pgp_control_emit_event(pgp_event_t e, uint16_t c) {
    (void)e;
    (void)c;
}
#include "../pgp_led_handler.c"

// Exercise the same settings operations used by physical buttons and companion commands.
client_state_t *get_client_state_entry_by_idx(int i) { return i >= 0 && i < 4 ? &clients[i] : NULL; }
int get_max_connections(void) { return 4; }
bool write_device_settings_to_nvs(uint8_t slot) {
    clients[slot].settings.dirty = false;
    return true;
}
bool write_global_settings_to_nvs(void) {
    global_settings.dirty = false;
    return true;
}
bool write_devices_settings_to_nvs(void) { return true; }
void advertise_if_needed(void) {}
void led_output_set_enabled(bool enabled) { (void)enabled; }
void log_levels_debug(void) {}
void log_levels_info(void) {}
void log_levels_verbose(void) {}
#include "../settings.c"
#include "../settings_actions.c"

static void packet(uint16_t conn, const uint8_t *data, size_t len) {
    if (!clients[conn].settings.mutex)
        clients[conn].settings.mutex = xSemaphoreCreateMutex();
    clients[conn].has_settings = true;
    clients[conn].settings.catch_mode = PGP_CATCH_ALL;
    clients[conn].settings.autospin = true;
    handle_led_notify_from_app(0, conn, data, (uint16_t)len);
}
#define PACKET(conn, name) packet(conn, name, sizeof(name))
static void catch_attempt(uint16_t conn) {
    const int before = fired_n;
    PACKET(conn, LED_POKEMON_IN_RANGE);
    advance_to(now_us + 3000 * MS);
    assert(fired_n == before + 1 && fired[fired_n - 1] == conn);
}
static void test_backoff_escalates_and_caps(void) {
    const unsigned wait_ms[] = {30000, 60000, 120000, 300000, 300000};
    for (unsigned i = 0; i < 5; ++i) {
        catch_attempt(0);
        const int64_t failed_at = now_us;
        PACKET(0, LED_BALLS_EMPTY);
        assert(autobutton_catch_waiting(0));
        // Duplicate warnings and normal green/yellow prompts cannot reset or extend the cooldown.
        PACKET(0, LED_BALLS_EMPTY);
        PACKET(0, LED_POKEMON_IN_RANGE);
        PACKET(0, LED_NEW_POKEMON_IN_RANGE);
        PACKET(0, LED_UNHANDLED);
        const int before = fired_n;
        advance_to(failed_at + (wait_ms[i] - 1) * MS);
        assert(fired_n == before && autobutton_catch_waiting(0));
        advance_to(failed_at + wait_ms[i] * MS);
        assert(!autobutton_catch_waiting(0));
        assert(fired_n == before); // Expiry never presses an old target blindly.
    }
    PACKET(0, LED_CAUGHT);
    catch_attempt(0);
    PACKET(0, LED_BALLS_EMPTY);
    advance_to(now_us + 30000 * MS);
    assert(!autobutton_catch_waiting(0)); // Successful catch resets the escalation.
}
static void test_backoff_keeps_spins_and_other_phones_active(void) {
    catch_attempt(0);
    PACKET(0, LED_BALLS_EMPTY);
    PACKET(0, LED_POKESTOP_IN_RANGE);
    advance_to(now_us + 3000 * MS);
    assert(fired_n == 2 && fired[1] == 0 && autobutton_catch_waiting(0));
    PACKET(0, LED_SPIN);
    assert(autobutton_catch_waiting(0)); // A spin does not prove Poké Balls were received.
    catch_attempt(1);
    assert(!autobutton_catch_waiting(1) && autobutton_catch_waiting(0));
    PACKET(0, LED_POKEMON_IN_RANGE);
    const int before = fired_n;
    advance_to(now_us + 3000 * MS);
    assert(fired_n == before);
}
static void test_only_recent_actual_catch_failures_back_off(void) {
    PACKET(0, LED_BALLS_EMPTY);
    assert(!autobutton_catch_waiting(0));
    PACKET(0, LED_POKESTOP_IN_RANGE);
    advance_to(now_us + 3000 * MS);
    PACKET(0, LED_BALLS_EMPTY);
    assert(!autobutton_catch_waiting(0)); // Stop out of range, not a catch failure.
    catch_attempt(0);
    advance_to(now_us + 16000 * MS);
    PACKET(0, LED_BALLS_EMPTY);
    assert(!autobutton_catch_waiting(0)); // Old catch context expires.
    catch_attempt(0);
    PACKET(0, LED_FLED);
    PACKET(0, LED_BALLS_EMPTY);
    assert(!autobutton_catch_waiting(0)); // A completed catch outcome consumes its context.
    catch_attempt(0);
    PACKET(0, LED_POKESTOP_IN_RANGE);
    PACKET(0, LED_BALLS_EMPTY);
    assert(!autobutton_catch_waiting(0)); // A new different target invalidates catch context.
}
static void test_queued_catches_cancel_and_new_targets_replace_them(void) {
    catch_attempt(0);
    PACKET(0, LED_POKEMON_IN_RANGE); // Another catch is queued but has not been sent.
    PACKET(0, LED_BALLS_EMPTY);
    advance_to(now_us + 3000 * MS);
    assert(fired_n == 1 && autobutton_catch_waiting(0));
    autobutton_reset_catch_backoff(0);
    assert(!autobutton_catch_waiting(0));
    PACKET(0, LED_POKEMON_IN_RANGE);
    PACKET(0, LED_POKESTOP_IN_RANGE);
    advance_to(now_us + 3000 * MS);
    assert(fired_n == 2); // Only the current spin target was pressed.
    PACKET(0, LED_BALLS_EMPTY);
    assert(!autobutton_catch_waiting(0));
    catch_attempt(0);
    PACKET(0, LED_BALLS_EMPTY);
    autobutton_reset_connection(0);
    assert(!autobutton_catch_waiting(0));
    catch_attempt(0);
    PACKET(0, LED_BALLS_EMPTY);
    advance_to(now_us + 30000 * MS);
    assert(!autobutton_catch_waiting(0)); // Reused connection starts at 30 seconds again.
}
static void test_send_failure_has_no_catch_context(void) {
    send_fail = 1;
    catch_attempt(0);
    PACKET(0, LED_BALLS_EMPTY);
    assert(!autobutton_catch_waiting(0));
}

static void test_settings_cancel_pending_actions_for_commands_and_buttons(void) {
    for (unsigned action = 0; action < 2; ++action) {
        // Spin off through the companion operation, then through the button broadcast.
        PACKET(0, LED_POKESTOP_IN_RANGE);
        PACKET(1, LED_POKESTOP_IN_RANGE);
        clients[0].cert_state = PGP_CERT_DONE;
        clients[1].cert_state = PGP_CERT_FRESH;
        if (action == 0)
            assert(settings_apply_device(0, SETTINGS_SPIN, 0) == SETTINGS_OK);
        else {
            unsigned count;
            assert(settings_toggle_connected(SETTINGS_SPIN, &count) == SETTINGS_OK && count == 1);
        }
        advance_to(now_us + 3000 * MS);
        assert(fired_n == 1 && fired[0] == 1); // Other phone remains active.
        reset();
    }
    PACKET(0, LED_POKEMON_IN_RANGE);
    assert(settings_apply_device(0, SETTINGS_CATCH, PGP_CATCH_OFF) == SETTINGS_OK);
    advance_to(now_us + 3000 * MS);
    assert(fired_n == 0);
    catch_attempt(0);
    PACKET(0, LED_BALLS_EMPTY);
    assert(autobutton_catch_waiting(0));
    assert(settings_apply_device(0, SETTINGS_CATCH, PGP_CATCH_ALL) == SETTINGS_OK);
    assert(!autobutton_catch_waiting(0));
}

static bool diagnostic_has(uint16_t event, uint32_t b) {
    for (unsigned i = 0; i < diagnostic_count; ++i)
        if (diagnostic_events[i].event == event && diagnostic_events[i].b == b)
            return true;
    return false;
}
static void test_diagnostic_decisions(void) {
    static const uint8_t short_prompt[] = {0, 0, 0, 1, 10, 0x80, 0};
    packet(0, short_prompt, sizeof(short_prompt));
    assert(diagnostic_has(DIAG_RESPONSE_SKIPPED, DIAG_SKIP_WINDOW));
    catch_attempt(0);
    assert(diagnostic_has(DIAG_RESPONSE_QUEUED, 1000));
    assert(diagnostic_has(DIAG_RESPONSE_SENT, ESP_OK));
    PACKET(0, LED_BALLS_EMPTY);
    assert(diagnostic_has(DIAG_COOLDOWN_START, 1));
    PACKET(0, LED_POKEMON_IN_RANGE);
    assert(diagnostic_has(DIAG_RESPONSE_SKIPPED, DIAG_SKIP_COOLDOWN));
    autobutton_reset_catch_backoff(0);
    assert(diagnostic_has(DIAG_COOLDOWN_END, 0));
    PACKET(0, LED_POKEMON_IN_RANGE);
    PACKET(0, LED_POKEMON_IN_RANGE);
    assert(diagnostic_has(DIAG_RESPONSE_CANCELED, 0));
    clients[0].settings.catch_mode = PGP_CATCH_OFF;
    handle_led_notify_from_app(0, 0, LED_POKEMON_IN_RANGE, sizeof(LED_POKEMON_IN_RANGE));
    assert(diagnostic_has(DIAG_RESPONSE_SKIPPED, DIAG_SKIP_OFF));
}

int main(void) {
    assert(init_autobutton());
    assert(timer_count == BUTTON_SLOTS);
    test_presses_fire_at_own_deadlines();
    reset();
    test_full_table_drops_press();
    reset();
    test_purge_cancels_only_that_connection();
    reset();
    test_stale_callback_after_reuse_is_noop();
    reset();
    test_inactive_connection_skipped();
    reset();
    test_timer_start_failure();
    reset();
    test_settings_cancel_pending_actions_for_commands_and_buttons();
    reset();
    test_backoff_escalates_and_caps();
    reset();
    test_backoff_keeps_spins_and_other_phones_active();
    reset();
    test_only_recent_actual_catch_failures_back_off();
    reset();
    test_queued_catches_cancel_and_new_targets_replace_them();
    reset();
    test_send_failure_has_no_catch_context();
    reset();
    test_diagnostic_decisions();
    printf("test_autobutton: scheduler and catch backoff all passed\n");
    return 0;
}

#endif

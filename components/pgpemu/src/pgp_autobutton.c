#include "pgp_autobutton.h"
#include "paper_diag.h"
#include <string.h>

#include "esp_bt.h"
#include "esp_gatts_api.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "log_tags.h"
#include "pgp_gatts.h"
#include "pgp_handshake_multi.h"

#define BUTTON_SLOTS 10

// One timer per pending press, so a press never waits behind another connection's delay.
typedef struct {
    bool in_use;
    esp_gatt_if_t gatts_if;
    uint16_t conn_id;
    int64_t due_us;
    pgp_button_kind_t kind;
    esp_timer_handle_t timer;
} button_slot_t;

static button_slot_t slots[BUTTON_SLOTS];
static portMUX_TYPE slots_lock = portMUX_INITIALIZER_UNLOCKED;
static uint32_t dropped_presses;

typedef struct {
    bool in_use, awaiting_result, waiting_reported;
    uint16_t conn_id;
    pgp_button_kind_t target, last_action;
    uint8_t failures;
    int64_t last_sent_us, blocked_until_us;
} catch_guard_t;
static catch_guard_t guards[BUTTON_SLOTS];

// Caller holds slots_lock. No client-state pointers cross tasks or disconnects.
static catch_guard_t *guard_for(uint16_t conn_id, bool create) {
    catch_guard_t *free_entry = NULL;
    for (int i = 0; i < BUTTON_SLOTS; ++i) {
        if (guards[i].in_use && guards[i].conn_id == conn_id)
            return &guards[i];
        if (!guards[i].in_use)
            free_entry = &guards[i];
    }
    if (create && free_entry) {
        memset(free_entry, 0, sizeof(*free_entry));
        free_entry->in_use = true;
        free_entry->conn_id = conn_id;
        return free_entry;
    }
    return NULL;
}
static bool blocked(const catch_guard_t *guard, pgp_button_kind_t kind, int64_t now) {
    return guard && kind != PGP_BUTTON_SPIN && guard->blocked_until_us > now;
}

static void press_button_cb(void *arg);

bool init_autobutton() {
    for (int i = 0; i < BUTTON_SLOTS; i++) {
        esp_timer_create_args_t args = {
            .callback = press_button_cb,
            .arg = (void *)(intptr_t)i,
            .dispatch_method = ESP_TIMER_TASK,
            .name = "autobutton",
        };
        if (esp_timer_create(&args, &slots[i].timer) != ESP_OK) {
            ESP_LOGE(BUTTON_TASK_TAG, "%s creating timer %d failed", __func__, i);
            while (--i >= 0) {
                esp_timer_delete(slots[i].timer);
            }
            return false;
        }
    }
    return true;
}

bool schedule_button_press(esp_gatt_if_t gatts_if, uint16_t conn_id, int delay_ms) {
    return schedule_action_button_press(gatts_if, conn_id, delay_ms, PGP_BUTTON_UNKNOWN);
}
bool schedule_action_button_press(esp_gatt_if_t gatts_if, uint16_t conn_id, int delay_ms,
                                  pgp_button_kind_t kind) {
    int64_t due_us = esp_timer_get_time() + (int64_t)delay_ms * 1000;
    int i;

    portENTER_CRITICAL(&slots_lock);
    catch_guard_t *guard = guard_for(conn_id, true);
    if (!guard || blocked(guard, kind, esp_timer_get_time())) {
        uint32_t reason = guard ? DIAG_SKIP_COOLDOWN : DIAG_SKIP_NO_SLOT;
        portEXIT_CRITICAL(&slots_lock);
        paper_diag_record(DIAG_RESPONSE_SKIPPED, conn_id, kind, reason);
        return false;
    }
    for (i = 0; i < BUTTON_SLOTS && slots[i].in_use; i++) {
    }
    if (i < BUTTON_SLOTS) {
        slots[i].in_use = true;
        slots[i].gatts_if = gatts_if;
        slots[i].conn_id = conn_id;
        slots[i].due_us = due_us;
        slots[i].kind = kind;
    }
    portEXIT_CRITICAL(&slots_lock);

    uint32_t failure_reason = DIAG_SKIP_NO_SLOT;
    // esp_timer_* stays outside the lock
    if (i < BUTTON_SLOTS && esp_timer_start_once(slots[i].timer, (uint64_t)delay_ms * 1000) != ESP_OK) {
        portENTER_CRITICAL(&slots_lock);
        slots[i].in_use = false;
        portEXIT_CRITICAL(&slots_lock);
        i = BUTTON_SLOTS;
        failure_reason = DIAG_SKIP_TIMER;
    }
    if (i == BUTTON_SLOTS) {
        paper_diag_record(DIAG_RESPONSE_SKIPPED, conn_id, kind, failure_reason);
        dropped_presses++;
        ESP_LOGW(BUTTON_TASK_TAG, "[%d] press dropped, %lu total", conn_id, (unsigned long)dropped_presses);
        return false;
    }
    paper_diag_record(DIAG_RESPONSE_QUEUED, conn_id, kind, (uint32_t)delay_ms);
    return true;
}

static void press_button_cb(void *arg) {
    button_slot_t *slot = &slots[(intptr_t)arg];
    esp_gatt_if_t gatts_if;
    uint16_t conn_id;
    pgp_button_kind_t kind;
    uint32_t skip_reason = 0;

    portENTER_CRITICAL(&slots_lock);
    // a callback that raced with purge and slot reuse sees the new, later due time and does nothing
    bool stale = !slot->in_use || esp_timer_get_time() < slot->due_us;
    gatts_if = slot->gatts_if;
    conn_id = slot->conn_id;
    kind = slot->kind;
    catch_guard_t *guard = guard_for(conn_id, false);
    if (!stale && (blocked(guard, kind, esp_timer_get_time()) ||
                   (kind != PGP_BUTTON_UNKNOWN && (!guard || guard->target != kind)))) {
        skip_reason = blocked(guard, kind, esp_timer_get_time()) ? DIAG_SKIP_COOLDOWN : DIAG_SKIP_TARGET;
        slot->in_use = false;
        stale = true;
    }
    if (!stale) {
        slot->in_use = false;
    }
    portEXIT_CRITICAL(&slots_lock);
    if (stale) {
        if (skip_reason)
            paper_diag_record(DIAG_RESPONSE_SKIPPED, conn_id, kind, skip_reason);
        return;
    }

    if (!is_connection_active(conn_id)) {
        paper_diag_record(DIAG_RESPONSE_SKIPPED, conn_id, kind, DIAG_SKIP_DISCONNECTED);
        ESP_LOGW(BUTTON_TASK_TAG, "Connection %d no longer active, skipping button press", conn_id);
        return;
    }

    // according to u/EeveesGalore's docs (https://i.imgur.com/7oWjMNu.png) button is
    // sampled every 50 ms byte 0 = samples0,1 (2=LSBit) byte 1 = samples2-9 (10=LSBit)
    // randomize at which sample the button press starts and ends (min. diff 200 ms)
    int press_start = esp_random() % 6; // start at sample 0-5
    int press_last = press_start + 4 + esp_random() % (10 - press_start - 4);
    //               ^--min value--^                  ^-min distance to 10-^
    int press_duration = press_last - press_start + 1;

    // set bits where the button is pressed
    uint16_t button_pattern = 0;
    for (int i = 0; i < 10; i++) {
        button_pattern <<= 1; // this gets shifted 10 times total
        if (i >= press_start && i <= press_last) {
            button_pattern |= 1; // button is pressed
        }
    }
    button_pattern &= 0x03ff; // just to be safe

    // make little endian byte array for sending
    uint8_t notify_data[2] = {(button_pattern >> 8) & 0x03, button_pattern & 0xff};

    ESP_LOGD(BUTTON_TASK_TAG, "[%d] pressing button, duration=%d ms", conn_id, press_duration * 50);
    const int64_t sent_at = esp_timer_get_time();
    portENTER_CRITICAL(&slots_lock);
    guard = guard_for(conn_id, false);
    if (!guard || blocked(guard, kind, sent_at) || (kind != PGP_BUTTON_UNKNOWN && guard->target != kind)) {
        skip_reason = blocked(guard, kind, sent_at) ? DIAG_SKIP_COOLDOWN : DIAG_SKIP_TARGET;
        portEXIT_CRITICAL(&slots_lock);
        paper_diag_record(DIAG_RESPONSE_SKIPPED, conn_id, kind, skip_reason);
        return;
    }
    guard->last_action = kind;
    guard->last_sent_us = sent_at;
    guard->awaiting_result = true;
    portEXIT_CRITICAL(&slots_lock);
    const esp_err_t err =
        esp_ble_gatts_send_indicate(gatts_if, conn_id, led_button_handle_table[IDX_CHAR_BUTTON_VAL],
                                    sizeof(notify_data), notify_data, false);
    paper_diag_record(DIAG_RESPONSE_SENT, conn_id, kind, (uint32_t)err);
    if (err != ESP_OK) {
        portENTER_CRITICAL(&slots_lock);
        guard = guard_for(conn_id, false);
        if (guard && guard->last_sent_us == sent_at)
            guard->awaiting_result = false;
        portEXIT_CRITICAL(&slots_lock);
    }
}

static void purge_queue(uint16_t conn_id, bool all, pgp_button_kind_t kind) {
    for (int i = 0; i < BUTTON_SLOTS; i++) {
        bool hit;
        pgp_button_kind_t canceled_kind;
        portENTER_CRITICAL(&slots_lock);
        hit = slots[i].in_use && slots[i].conn_id == conn_id &&
              (all || slots[i].kind == kind ||
               (kind == PGP_BUTTON_CATCH && slots[i].kind == PGP_BUTTON_UNKNOWN));
        if (hit) {
            canceled_kind = slots[i].kind;
            slots[i].in_use = false;
        }
        portEXIT_CRITICAL(&slots_lock);
        if (hit) {
            paper_diag_record(DIAG_RESPONSE_CANCELED, conn_id, canceled_kind, 0);
            esp_timer_stop(slots[i].timer); // may already have fired
        }
    }
}

void purge_button_queue_for_connection(uint16_t conn_id) { purge_queue(conn_id, true, PGP_BUTTON_UNKNOWN); }
void purge_action_button_queue(uint16_t conn_id, pgp_button_kind_t kind) {
    purge_queue(conn_id, false, kind);
}

void autobutton_set_target(uint16_t conn_id, pgp_button_kind_t kind) {
    purge_button_queue_for_connection(conn_id);
    portENTER_CRITICAL(&slots_lock);
    catch_guard_t *guard = guard_for(conn_id, true);
    if (guard) {
        guard->target = kind;
        if (guard->last_action != kind)
            guard->awaiting_result = false;
    }
    portEXIT_CRITICAL(&slots_lock);
}
void autobutton_note_result(uint16_t conn_id, pgp_button_result_t result) {
    const int64_t now = esp_timer_get_time();
    bool backoff = false;
    bool ended = false;
    unsigned cooldown_seconds = 0, level = 0;
    portENTER_CRITICAL(&slots_lock);
    catch_guard_t *guard = guard_for(conn_id, false);
    if (guard) {
        // Consume each sent attempt at most once. A stale or spin-related red signal
        // is not evidence that catching is out of balls.
        if (result == PGP_RESULT_AMBIGUOUS_FAILURE && guard->awaiting_result &&
            guard->last_action == PGP_BUTTON_CATCH && guard->target == PGP_BUTTON_CATCH &&
            now - guard->last_sent_us <= 15000000LL) {
            static const unsigned seconds[] = {30, 60, 120, 300};
            const unsigned index = guard->failures < 3 ? guard->failures : 3;
            guard->blocked_until_us = now + seconds[index] * 1000000LL;
            guard->waiting_reported = true;
            cooldown_seconds = seconds[index];
            level = index + 1;
            if (guard->failures < 3)
                ++guard->failures;
            backoff = true;
        } else if (result == PGP_RESULT_CAUGHT) {
            ended = guard->waiting_reported;
            guard->waiting_reported = false;
            guard->blocked_until_us = 0;
            guard->failures = 0;
        }
        guard->awaiting_result = false;
    }
    portEXIT_CRITICAL(&slots_lock);
    if (backoff) {
        paper_diag_record(DIAG_COOLDOWN_START, conn_id, cooldown_seconds, level);
        purge_action_button_queue(conn_id, PGP_BUTTON_CATCH);
        ESP_LOGI(BUTTON_TASK_TAG, "[%d] Catch cooldown started", conn_id);
    }
    if (ended)
        paper_diag_record(DIAG_COOLDOWN_END, conn_id, 1, 0);
}
bool autobutton_catch_waiting(uint16_t conn_id) {
    const int64_t now = esp_timer_get_time();
    portENTER_CRITICAL(&slots_lock);
    catch_guard_t *guard = guard_for(conn_id, false);
    const bool waiting = blocked(guard, PGP_BUTTON_CATCH, now);
    bool ended = guard && !waiting && guard->waiting_reported;
    if (ended)
        guard->waiting_reported = false;
    portEXIT_CRITICAL(&slots_lock);
    if (ended)
        paper_diag_record(DIAG_COOLDOWN_END, conn_id, 0, 0);
    return waiting;
}
void autobutton_reset_catch_backoff(uint16_t conn_id) {
    purge_action_button_queue(conn_id, PGP_BUTTON_CATCH);
    portENTER_CRITICAL(&slots_lock);
    catch_guard_t *guard = guard_for(conn_id, false);
    bool ended = guard && guard->waiting_reported;
    if (guard) {
        guard->waiting_reported = false;
        guard->blocked_until_us = 0;
        guard->failures = 0;
        guard->awaiting_result = false;
    }
    portEXIT_CRITICAL(&slots_lock);
    if (ended)
        paper_diag_record(DIAG_COOLDOWN_END, conn_id, 2, 0);
}
void autobutton_reset_connection(uint16_t conn_id) {
    purge_button_queue_for_connection(conn_id);
    portENTER_CRITICAL(&slots_lock);
    catch_guard_t *guard = guard_for(conn_id, false);
    bool ended = guard && guard->waiting_reported;
    if (guard)
        memset(guard, 0, sizeof(*guard));
    portEXIT_CRITICAL(&slots_lock);
    if (ended)
        paper_diag_record(DIAG_COOLDOWN_END, conn_id, 3, 0);
}

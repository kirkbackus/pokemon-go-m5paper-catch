#include "protocol_bridge.h"
#include "paper_credentials.h"
#include "paper_hooks.h"
#include "paper_diag.h"
#include "paper_diagnostics.h"
#include "battery.h"
#include "config_secrets.h"
#include "config_storage.h"
#include "crash_report.h"
#include "forget_pairings.h"
#include "known_devices.h"
#include "led_output.h"
#include "lifetime_stats.h"
#include "log_tags.h"
#include "pgp_autobutton.h"
#include "pgp_bluetooth.h"
#include "pgp_gap.h"
#include "pgp_gatts.h"
#include "pgp_handshake_multi.h"
#include "pgp_ota.h"
#include "secrets.h"
#include "settings.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/semphr.h"
#include <stdio.h>
#include <string.h>

// Never held during rendering, display refreshes, or I2C transactions.
static SemaphoreHandle_t protocol_mutex;
static paper_counts_t session;
static char notice[40];
static bool ota_notice;
static int64_t last_flush;
static portMUX_TYPE battery_lock = portMUX_INITIALIZER_UNLOCKED;
static uint8_t percent = 100;
static uint32_t millivolts;
static bool led_enabled = true;

void paper_gap_callback(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param) {
    xSemaphoreTakeRecursive(protocol_mutex, portMAX_DELAY);
    gap_event_handler(event, param);
    xSemaphoreGiveRecursive(protocol_mutex);
}
void paper_gatts_callback(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if,
                          esp_ble_gatts_cb_param_t *param) {
    xSemaphoreTakeRecursive(protocol_mutex, portMAX_DELAY);
    gatts_event_handler(event, gatts_if, param);
    xSemaphoreGiveRecursive(protocol_mutex);
}
void paper_game_event(pgp_event_t event, uint16_t conn_id) {
    // Called under protocol_mutex on BTC_TASK.
    paper_diag_record(DIAG_GAME_EVENT, conn_id, event, 0);
    if (event == PGP_EVENT_GAME_CONNECTED || event == PGP_EVENT_GAME_DISCONNECTED)
        autobutton_reset_connection(conn_id);
    if (event == PGP_EVENT_GAME_CONNECTED && !ota_notice)
        notice[0] = '\0';
    if (event == PGP_EVENT_CAUGHT)
        session.caught++;
    if (event == PGP_EVENT_FLED)
        session.fled++;
    if (event == PGP_EVENT_ITEMS_RECEIVED)
        session.spins++;
}
esp_err_t paper_protocol_start(paper_protocol_kind_t kind) {
    if (kind != PAPER_GO_PLUS)
        return ESP_ERR_NOT_SUPPORTED;
    protocol_mutex = xSemaphoreCreateRecursiveMutex();
    if (!protocol_mutex)
        return ESP_ERR_NO_MEM;
    forget_pairings_if_requested();
    init_settings_nvs_partition();
    paper_diagnostics_start();
    if (!init_secrets_partition())
        return ESP_FAIL;
    crash_report_init();
    init_global_settings();
    read_stored_global_settings(false);
    const paper_identity_source_t identity = paper_load_credentials();
    paper_diag_record(DIAG_IDENTITY, DIAG_NO_CONNECTION, identity, 0);
    ESP_LOGI("paper", "GO Plus identity: %s",
             identity == PAPER_IDENTITY_STORED ? "stored credentials" : "bundled shared default");
    global_settings_ready();
    log_levels_info();
    known_devices_init();
    init_led_output(!PGP_VALID(), false);
    led_output_set_enabled(get_setting(&global_settings.led_enabled));
    if (PGP_VALID() && !init_autobutton())
        return ESP_ERR_NO_MEM;
    if (!pgp_adv_init() || !init_bluetooth())
        return ESP_FAIL;
    pgp_ota_init();
    advertise_if_needed();
    ESP_LOGI("paper", "GO Plus backend ready; credentials %s", PGP_VALID() ? "loaded" : "required");
    return ESP_OK;
}
void paper_protocol_snapshot(paper_snapshot_t *out) {
    memset(out, 0, sizeof(*out));
    xSemaphoreTakeRecursive(protocol_mutex, portMAX_DELAY);
    out->credentials = PGP_VALID();
    out->paused = !get_setting(&global_settings.advertising_enabled);
    out->advertising = pgp_adv_get_state() == ADV_ON;
    out->session = session;
    if (ota_notice && !pgp_ota_is_armed()) {
        notice[0] = '\0';
        ota_notice = false;
    }
    memcpy(out->notice, notice, sizeof(notice));
    int catches = 0, spins = 0;
    for (int i = 0; i < get_max_connections(); ++i) {
        client_state_t *c = get_client_state_entry_by_idx(i);
        if (!c)
            continue;
        if (c->cert_state != PGP_CERT_DONE) {
            out->pairing |= c->cert_state != PGP_CERT_FRESH;
            continue;
        }
        out->connections++;
        if (c->settings.catch_mode != PGP_CATCH_OFF && autobutton_catch_waiting(c->conn_id))
            out->catch_waiting++;
        catches += c->settings.catch_mode == PGP_CATCH_ALL;
        spins += c->settings.autospin;
        if (c->settings.catch_mode == PGP_CATCH_NEW_ONLY)
            out->catch_mode = 2;
        if (c->warning)
            out->warning = c->warning;
        uint32_t seconds = pdTICKS_TO_MS(xTaskGetTickCount() - c->connection_start) / 1000;
        if (seconds > out->connected_seconds)
            out->connected_seconds = seconds;
    }
    if (out->catch_mode != 2)
        out->catch_mode = catches == 0 ? 0 : catches == out->connections ? 1 : 2;
    out->spin_mode = spins == 0 ? 0 : spins == out->connections ? 1 : 2;
    uint8_t devices[KNOWN_DEVICES_LIST_MAX_LEN];
    size_t len = 0;
    if (known_devices_list(devices, sizeof(devices), &len) == KNOWN_DEVICES_OK) {
        for (uint8_t i = 0; i < devices[0]; ++i) {
            uint32_t totals[LIFETIME_STAT_COUNT];
            uint16_t current[LIFETIME_STAT_COUNT];
            bool connected;
            lifetime_stats_get(devices + 1 + i * KNOWN_DEVICE_WIRE_LEN, totals, current, &connected);
            out->lifetime.caught += totals[LIFETIME_CAUGHT];
            out->lifetime.fled += totals[LIFETIME_FLED];
            out->lifetime.spins += totals[LIFETIME_SPIN];
        }
    }
    int64_t now = esp_timer_get_time();
    if (now - last_flush >= 60000000) {
        lifetime_stats_flush_all();
        last_flush = now;
    }
    xSemaphoreGiveRecursive(protocol_mutex);
}
void paper_protocol_action(paper_action_t action) {
    xSemaphoreTakeRecursive(protocol_mutex, portMAX_DELAY);
    notice[0] = '\0';
    ota_notice = false;
    if (action == PAPER_ARM_OTA) {
        pgp_ota_arm();
        ota_notice = true;
        snprintf(notice, sizeof(notice), "Update window open for 2 minutes");
    } else if (action == PAPER_TOGGLE_RADIO) {
        if (PGP_VALID()) {
            bool enabled = !get_setting(&global_settings.advertising_enabled);
            set_setting_bool(&global_settings.advertising_enabled, enabled);
            lifetime_stats_flush_all();
            if (!enabled)
                pgp_disconnect();
            advertise_if_needed();
            snprintf(notice, sizeof(notice), "%s",
                     enabled ? "Ready to pair again" : "Paused; hold C to resume");
        }
    } else {
        int count = 0;
        bool all_on = true;
        for (int i = 0; i < get_max_connections(); ++i) {
            client_state_t *c = get_client_state_entry_by_idx(i);
            if (!c || c->cert_state != PGP_CERT_DONE)
                continue;
            count++;
            all_on &=
                action == PAPER_TOGGLE_CATCH ? c->settings.catch_mode == PGP_CATCH_ALL : c->settings.autospin;
        }
        if (!count)
            snprintf(notice, sizeof(notice), "Connect in Pokemon GO first");
        for (int i = 0; i < get_max_connections(); ++i) {
            client_state_t *c = get_client_state_entry_by_idx(i);
            if (!c || c->cert_state != PGP_CERT_DONE)
                continue;
            bool ok = action == PAPER_TOGGLE_CATCH ? set_device_autocatch(i, !all_on)
                                                   : set_device_autospin(i, !all_on);
            if (all_on)
                purge_action_button_queue(c->conn_id,
                                          action == PAPER_TOGGLE_CATCH ? PGP_BUTTON_CATCH : PGP_BUTTON_SPIN);
            if (!ok || !write_device_settings_to_nvs(i))
                snprintf(notice, sizeof(notice), "Could not save; please retry");
        }
    }
    xSemaphoreGiveRecursive(protocol_mutex);
}
void init_battery(void) {}
void paper_battery_update(int p, int mv) {
    portENTER_CRITICAL(&battery_lock);
    if (p >= 0 && p <= 100)
        percent = (uint8_t)p;
    if (mv > 0)
        millivolts = (uint32_t)mv;
    portEXIT_CRITICAL(&battery_lock);
}
uint8_t battery_get_percent(void) {
    portENTER_CRITICAL(&battery_lock);
    uint8_t p = percent;
    portEXIT_CRITICAL(&battery_lock);
    return p;
}
uint32_t battery_get_mv(void) {
    portENTER_CRITICAL(&battery_lock);
    uint32_t mv = millivolts;
    portEXIT_CRITICAL(&battery_lock);
    return mv;
}
// PaperColor's PMIC/LEDs replace the C3 GPIO8 and ADC implementations.
void init_led_output(bool provisioning, bool crashed) {
    (void)provisioning;
    (void)crashed;
}
void led_output_set_enabled(bool enabled) {
    portENTER_CRITICAL(&battery_lock);
    led_enabled = enabled;
    portEXIT_CRITICAL(&battery_lock);
}
bool paper_status_led_enabled(void) {
    portENTER_CRITICAL(&battery_lock);
    bool enabled = led_enabled;
    portEXIT_CRITICAL(&battery_lock);
    return enabled;
}
bool get_led_advertising(void) { return pgp_adv_get_state() == ADV_ON; }

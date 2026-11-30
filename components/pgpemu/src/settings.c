#include "settings.h"
#include "paper_diag.h"

#include "esp_log.h"
#include "mutex_helpers.h"
#include "pgp_handshake_multi.h"

#include <stdint.h>

// runtime settings
GlobalSettings global_settings = {
    .mutex = NULL,
    .target_active_connections = 1,
    .log_level = 1,
    .advertising_enabled = true,
    .led_enabled = true,
};

void init_global_settings() {
    global_settings.dirty = false;
    global_settings.mutex = xSemaphoreCreateMutex();
    xSemaphoreTake(global_settings.mutex, portMAX_DELAY); // block until end of this function
}

void global_settings_ready() { xSemaphoreGive(global_settings.mutex); }

bool cycle_log_level(uint8_t *var) {
    if (!var || !mutex_acquire_timeout(global_settings.mutex, 10000)) {
        return false;
    }

    global_settings.dirty = true;
    (*var)++;

    if (*var > 3) {
        *var = 1;
    }

    mutex_release(global_settings.mutex);
    return true;
}

bool toggle_setting(bool *var) {
    if (!var || !mutex_acquire_timeout(global_settings.mutex, 10000)) {
        return false;
    }
    *var = !*var;
    global_settings.dirty = true;
    mutex_release(global_settings.mutex);
    return true;
}

bool toggle_device_autospin(uint8_t c) {
    client_state_t *entry = get_client_state_entry_by_idx(c);
    if (entry == NULL || !entry->has_settings) {
        return false;
    }

    bool next = !entry->settings.autospin;
    return set_device_autospin(c, next) && next;
}

bool toggle_device_autocatch(uint8_t c) {
    client_state_t *entry = get_client_state_entry_by_idx(c);
    if (entry == NULL || !entry->has_settings) {
        return false;
    }

    uint8_t mode = entry->settings.catch_mode == PGP_CATCH_OFF ? PGP_CATCH_ALL : PGP_CATCH_OFF;
    return set_device_catch_mode(c, mode) && mode == PGP_CATCH_ALL;
}

bool set_device_autospin(uint8_t c, bool val) {
    client_state_t *entry = get_client_state_entry_by_idx(c);
    if (!entry || !entry->has_settings || !mutex_acquire_timeout(entry->settings.mutex, 10000))
        return false;
    bool old = entry->settings.autospin;
    entry->settings.dirty |= old != val;
    entry->settings.autospin = val;
    mutex_release(entry->settings.mutex);
    paper_diag_record(DIAG_SETTING_CHANGED, entry->conn_id, 2, (old << 8) | val);
    return true;
}

bool set_device_catch_mode(uint8_t c, uint8_t mode) {
    client_state_t *entry = get_client_state_entry_by_idx(c);
    if (entry == NULL || !entry->has_settings || mode > PGP_CATCH_NEW_ONLY ||
        !mutex_acquire_timeout(entry->settings.mutex, 10000)) {
        return false;
    }
    uint8_t old = entry->settings.catch_mode;
    entry->settings.dirty |= old != mode;
    entry->settings.catch_mode = mode;
    mutex_release(entry->settings.mutex);
    paper_diag_record(DIAG_SETTING_CHANGED, entry->conn_id, 1, (old << 8) | mode);
    return true;
}

bool set_device_autocatch(uint8_t c, bool val) {
    return set_device_catch_mode(c, val ? PGP_CATCH_ALL : PGP_CATCH_OFF);
}

bool set_setting_bool(bool *var, bool val) {
    if (!var || !mutex_acquire_timeout(global_settings.mutex, 10000)) {
        return false;
    }

    global_settings.dirty |= *var != val;
    *var = val;

    mutex_release(global_settings.mutex);
    return true;
}

bool get_setting(bool *var) {
    if (!var || !xSemaphoreTake(global_settings.mutex, portMAX_DELAY)) {
        return false;
    }

    bool result = *var;

    xSemaphoreGive(global_settings.mutex);
    return result;
}

char *get_setting_log_value(bool *var) { return get_setting(var) ? "on" : "off"; }

uint8_t get_setting_uint8(uint8_t *var) {
    if (!var || !xSemaphoreTake(global_settings.mutex, portMAX_DELAY)) {
        return 0;
    }

    uint8_t result = *var;

    xSemaphoreGive(global_settings.mutex);
    return result;
}

bool set_setting_uint8(uint8_t *var, const uint8_t val) {
    if (!var || !xSemaphoreTake(global_settings.mutex, portMAX_DELAY)) {
        return false;
    }

    global_settings.dirty |= *var != val;
    *var = val;

    xSemaphoreGive(global_settings.mutex);
    return true;
}

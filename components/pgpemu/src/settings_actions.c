#include "settings_actions.h"
#include "settings.h"
#include "config_storage.h"
#include "led_output.h"
#include "log_tags.h"
#include "pgp_autobutton.h"
#include "pgp_gap.h"
#include "pgp_handshake_multi.h"

static client_state_t *device_for(uint8_t slot) {
    if (slot >= get_max_connections())
        return NULL;
    client_state_t *entry = get_client_state_entry_by_idx(slot);
    return entry && entry->has_settings ? entry : NULL;
}

settings_result_t settings_apply_device(uint8_t slot, settings_device_option_t option, uint8_t value) {
    client_state_t *entry = device_for(slot);
    if (!entry || (option != SETTINGS_CATCH && option != SETTINGS_SPIN) ||
        value > (option == SETTINGS_CATCH ? PGP_CATCH_NEW_ONLY : 1))
        return SETTINGS_INVALID;
    bool applied =
        option == SETTINGS_CATCH ? set_device_catch_mode(slot, value) : set_device_autospin(slot, value != 0);
    if (!applied)
        return SETTINGS_FAILED;
    if (option == SETTINGS_CATCH)
        autobutton_reset_catch_backoff(entry->conn_id);
    else if (!value)
        purge_action_button_queue(entry->conn_id, PGP_BUTTON_SPIN);
    return entry->settings.dirty && !write_device_settings_to_nvs(slot) ? SETTINGS_FAILED : SETTINGS_OK;
}

settings_result_t settings_toggle_device(uint8_t slot, settings_device_option_t option, uint8_t *value) {
    client_state_t *entry = device_for(slot);
    if (!entry || !value || (option != SETTINGS_CATCH && option != SETTINGS_SPIN))
        return SETTINGS_INVALID;
    *value = option == SETTINGS_CATCH
                 ? (entry->settings.catch_mode == PGP_CATCH_OFF ? PGP_CATCH_ALL : PGP_CATCH_OFF)
                 : !entry->settings.autospin;
    return settings_apply_device(slot, option, *value);
}

settings_result_t settings_toggle_connected(settings_device_option_t option, unsigned *count) {
    if (!count || (option != SETTINGS_CATCH && option != SETTINGS_SPIN))
        return SETTINGS_INVALID;
    *count = 0;
    bool all_on = true;
    for (int i = 0; i < get_max_connections(); ++i) {
        client_state_t *entry = device_for(i);
        if (!entry || entry->cert_state != PGP_CERT_DONE)
            continue;
        ++*count;
        all_on &=
            option == SETTINGS_CATCH ? entry->settings.catch_mode == PGP_CATCH_ALL : entry->settings.autospin;
    }
    settings_result_t result = SETTINGS_OK;
    for (int i = 0; i < get_max_connections(); ++i) {
        client_state_t *entry = device_for(i);
        if (entry && entry->cert_state == PGP_CERT_DONE &&
            settings_apply_device(i, option, !all_on) != SETTINGS_OK)
            result = SETTINGS_FAILED;
    }
    return result;
}

settings_result_t settings_apply_global(settings_global_option_t option, uint8_t value, bool persist) {
    bool applied;
    switch (option) {
    case SETTINGS_ADVERTISING:
        if (value > 1)
            return SETTINGS_INVALID;
        applied = set_setting_bool(&global_settings.advertising_enabled, value != 0);
        break;
    case SETTINGS_CONNECTION_LIMIT:
        if (!value || value > get_max_connections())
            return SETTINGS_INVALID;
        applied = set_setting_uint8(&global_settings.target_active_connections, value);
        break;
    case SETTINGS_LOG_LEVEL:
        if (value < 1 || value > 3)
            return SETTINGS_INVALID;
        applied = set_setting_uint8(&global_settings.log_level, value);
        break;
    case SETTINGS_LEDS:
        if (value > 1)
            return SETTINGS_INVALID;
        applied = set_setting_bool(&global_settings.led_enabled, value != 0);
        break;
    default:
        return SETTINGS_INVALID;
    }
    if (!applied)
        return SETTINGS_FAILED;
    // Runtime effects apply even if persistence fails, and retrying reconciles them again.
    if (option == SETTINGS_ADVERTISING || option == SETTINGS_CONNECTION_LIMIT)
        advertise_if_needed();
    else if (option == SETTINGS_LEDS)
        led_output_set_enabled(value != 0);
    else if (value == 3)
        log_levels_verbose();
    else if (value == 2)
        log_levels_info();
    else
        log_levels_debug();
    return persist && global_settings.dirty && !write_global_settings_to_nvs() ? SETTINGS_FAILED
                                                                               : SETTINGS_OK;
}

bool settings_save_all(void) {
    bool global_ok = write_global_settings_to_nvs();
    bool devices_ok = write_devices_settings_to_nvs();
    return global_ok && devices_ok;
}

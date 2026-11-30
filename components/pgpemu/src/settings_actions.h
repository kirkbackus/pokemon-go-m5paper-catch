#pragma once
#include <stdbool.h>
#include <stdint.h>

// Call under the application's protocol mutex, like the BLE callbacks and button bridge.
// Failed saves retain the applied runtime value and dirty state for a later retry.
typedef enum { SETTINGS_OK, SETTINGS_INVALID, SETTINGS_FAILED } settings_result_t;
typedef enum { SETTINGS_CATCH, SETTINGS_SPIN } settings_device_option_t;
typedef enum {
    SETTINGS_ADVERTISING,
    SETTINGS_CONNECTION_LIMIT,
    SETTINGS_LOG_LEVEL,
    SETTINGS_LEDS
} settings_global_option_t;

settings_result_t settings_apply_device(uint8_t slot, settings_device_option_t option, uint8_t value);
settings_result_t settings_toggle_device(uint8_t slot, settings_device_option_t option, uint8_t *value);
// Buttons enable all game phones unless all are already on; then they disable all.
settings_result_t settings_toggle_connected(settings_device_option_t option, unsigned *count);
// persist=false is used for the temporary physical-button advertising pause.
settings_result_t settings_apply_global(settings_global_option_t option, uint8_t value, bool persist);
bool settings_save_all(void);

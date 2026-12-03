#pragma once
#include <stdbool.h>
#include <stdint.h>

// Numeric events only. Never pass credentials, Bluetooth addresses, or packet bytes.
typedef enum {
    DIAG_BOOT = 1,
    DIAG_IDENTITY,
    DIAG_GAME_EVENT,
    DIAG_GAME_PACKET,
    DIAG_PROMPT,
    DIAG_RESPONSE_REQUEST,
    DIAG_RESPONSE_QUEUED,
    DIAG_RESPONSE_SKIPPED,
    DIAG_RESPONSE_CANCELED,
    DIAG_RESPONSE_SENT,
    DIAG_COOLDOWN_START,
    DIAG_COOLDOWN_END,
    DIAG_BUTTON,
    DIAG_SETTING_CHANGED,
    DIAG_SETTINGS_LOADED,
    DIAG_CONTROL_SETTING,
    DIAG_DISPLAY,
    DIAG_HEALTH,
    DIAG_SETTINGS_SAVED,
    DIAG_RESPONSE_TIMEOUT,
    DIAG_LED_READY,
    DIAG_AUDIO_READY,
    DIAG_AUDIO_CUE,
    DIAG_AUDIO_SETTING,
    DIAG_AUDIO_DROPPED,
    DIAG_AUDIO_POWER,
} paper_diag_event_t;

typedef enum {
    DIAG_SKIP_OFF = 1,
    DIAG_SKIP_COOLDOWN,
    DIAG_SKIP_WINDOW,
    DIAG_SKIP_NO_SLOT,
    DIAG_SKIP_TIMER,
    DIAG_SKIP_DISCONNECTED,
    DIAG_SKIP_TARGET,
    DIAG_SKIP_NO_SETTINGS,
    DIAG_SKIP_PACKET,
} paper_diag_skip_t;

#define DIAG_NO_CONNECTION UINT16_MAX

#ifdef __cplusplus
extern "C" {
#endif
#if defined(ESP_PLATFORM) || defined(PAPER_DIAG_TEST)
// Task context only. Queue insertion never waits for storage or USB.
void paper_diag_record(uint16_t event, uint16_t conn_id, uint32_t a, uint32_t b);
// For controlled restarts and export, never for game callbacks or timer callbacks.
bool paper_diag_flush(uint32_t timeout_ms);
#else
static inline void paper_diag_record(uint16_t event, uint16_t conn_id, uint32_t a, uint32_t b) {
    (void)event;
    (void)conn_id;
    (void)a;
    (void)b;
}
static inline bool paper_diag_flush(uint32_t timeout_ms) {
    (void)timeout_ms;
    return true;
}
#endif
#ifdef __cplusplus
}
#endif

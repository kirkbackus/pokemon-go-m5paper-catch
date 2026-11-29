#pragma once
#include "paper_snapshot.h"
#include "esp_err.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { PAPER_GO_PLUS, PAPER_GO_PLUS_PLUS } paper_protocol_kind_t;
typedef enum { PAPER_TOGGLE_CATCH, PAPER_TOGGLE_SPIN, PAPER_TOGGLE_RADIO, PAPER_ARM_OTA } paper_action_t;
esp_err_t paper_protocol_start(paper_protocol_kind_t kind);
void paper_protocol_snapshot(paper_snapshot_t *out);
void paper_protocol_action(paper_action_t action);
void paper_battery_update(int percent, int millivolts);
bool paper_status_led_enabled(void);
#ifdef __cplusplus
}
#endif

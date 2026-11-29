#pragma once
// Implemented by main/protocol_bridge.c.
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "pgp_control.h"
void paper_gap_callback(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t* param);
void paper_gatts_callback(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if, esp_ble_gatts_cb_param_t* param);
void paper_game_event(pgp_event_t event, uint16_t conn_id);

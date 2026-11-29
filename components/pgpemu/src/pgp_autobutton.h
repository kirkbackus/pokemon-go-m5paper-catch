#ifndef PGP_AUTOBUTTON_H
#define PGP_AUTOBUTTON_H

#include "esp_gatt_defs.h"
#include "pgp_catch_backoff.h"

#include <stdbool.h>
#include <stdint.h>

bool init_autobutton();

// Presses the button on conn_id after delay_ms. Never blocks; returns false (press dropped) when no slot is
// free.
bool schedule_button_press(esp_gatt_if_t gatts_if, uint16_t conn_id, int delay_ms);

// Catch/unknown presses are suppressed during backoff; spins remain eligible.
bool schedule_action_button_press(esp_gatt_if_t gatts_if, uint16_t conn_id, int delay_ms,
                                  pgp_button_kind_t kind);
void purge_action_button_queue(uint16_t conn_id, pgp_button_kind_t kind);

void purge_button_queue_for_connection(uint16_t conn_id);

#endif /* PGP_AUTOBUTTON_H */

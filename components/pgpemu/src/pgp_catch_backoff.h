#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum { PGP_BUTTON_UNKNOWN, PGP_BUTTON_CATCH, PGP_BUTTON_SPIN } pgp_button_kind_t;
typedef enum {
    PGP_RESULT_AMBIGUOUS_FAILURE,
    PGP_RESULT_CAUGHT,
    PGP_RESULT_FLED,
    PGP_RESULT_SPUN,
    PGP_RESULT_OTHER_FAILURE,
} pgp_button_result_t;

// Runtime state lives in the button scheduler, protected by its critical section.
// A fresh target invalidates queued presses for the preceding target.
void autobutton_set_target(uint16_t conn_id, pgp_button_kind_t kind);
void autobutton_note_result(uint16_t conn_id, pgp_button_result_t result);
bool autobutton_catch_waiting(uint16_t conn_id);
void autobutton_reset_catch_backoff(uint16_t conn_id);
void autobutton_reset_connection(uint16_t conn_id);

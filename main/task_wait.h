#pragma once
#include <stdint.h>
#include "freertos/FreeRTOS.h"

// The extra tick prevents an early timeout when a wait starts just before a tick.
// UINT32_MAX represents an event-only wait, not a periodic polling interval.
static inline TickType_t paper_task_wait_ticks(uint32_t ms) {
    return ms == UINT32_MAX ? portMAX_DELAY : pdMS_TO_TICKS(ms) + 1;
}

#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t caught, fled, spins;
} paper_counts_t;

typedef struct {
    bool credentials, paused, advertising, pairing;
    uint8_t connections, warning;
    uint8_t catch_waiting; // Number of enabled game links in catch cooldown.
    // 0 off, 1 on, 2 mixed (also used for new-only catching).
    uint8_t catch_mode, spin_mode;
    uint32_t connected_seconds;
    paper_counts_t session, lifetime;
    char notice[40];
} paper_snapshot_t;

#pragma once
#include "nvs.h"
#include <stdbool.h>
#include <stdint.h>

#define DIAG_BLOCK_COUNT 64
#define DIAG_RECORDS_PER_BLOCK 32
#define DIAG_CAPACITY (DIAG_BLOCK_COUNT * DIAG_RECORDS_PER_BLOCK)
#define DIAG_FORMAT 1

typedef struct {
    uint64_t ms;
    uint32_t boot;
    uint16_t event, conn;
    uint32_t a, b;
} diag_record_t;

typedef struct {
    uint32_t magic, format;
    uint64_t sequence;
    char firmware[16];
    uint32_t count, crc;
    diag_record_t records[DIAG_RECORDS_PER_BLOCK];
} diag_block_t;

typedef struct {
    nvs_handle_t handle;
    bool ready;
    uint32_t boot, read_errors;
    uint32_t saved_count;
    diag_block_t current;
} diag_store_t;

// The caller serializes access. Failed writes keep the pending block for retry.
bool diag_store_open(diag_store_t *store, const char *firmware);
bool diag_store_append(diag_store_t *store, const diag_record_t *record);
bool diag_store_flush(diag_store_t *store);
// Includes current RAM records, replacing their older saved copy. Oldest block first.
size_t diag_store_snapshot(diag_store_t *store, diag_block_t blocks[DIAG_BLOCK_COUNT]);

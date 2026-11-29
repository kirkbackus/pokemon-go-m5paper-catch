#include "diag_store.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DIAG_MAGIC 0x50434447u
_Static_assert(sizeof(diag_record_t) == 24, "Diagnostic record format");
_Static_assert(offsetof(diag_block_t, records) == 40, "Diagnostic block format");

static uint32_t crc(const diag_block_t *block) {
    const uint8_t *bytes = (const uint8_t *)block;
    uint32_t value = UINT32_MAX;
    for (size_t i = 0; i < sizeof(*block); ++i) {
        uint8_t byte = i >= offsetof(diag_block_t, crc) && i < offsetof(diag_block_t, records) ? 0 : bytes[i];
        value ^= byte;
        for (unsigned bit = 0; bit < 8; ++bit)
            value = (value >> 1) ^ (0xedb88320u & (0u - (value & 1u)));
    }
    return ~value;
}
static bool valid(const diag_block_t *block, unsigned slot) {
    return block->magic == DIAG_MAGIC && block->format == DIAG_FORMAT && block->sequence > 0 &&
           (block->sequence - 1) % DIAG_BLOCK_COUNT == slot && block->count > 0 &&
           block->count <= DIAG_RECORDS_PER_BLOCK && block->firmware[15] == '\0' && block->crc == crc(block);
}
static void key_for(unsigned slot, char key[8]) { snprintf(key, 8, "b%02u", slot); }
static bool read_block(diag_store_t *store, unsigned slot, diag_block_t *block) {
    char key[8];
    key_for(slot, key);
    size_t length = sizeof(*block);
    esp_err_t err = nvs_get_blob(store->handle, key, block, &length);
    if (err == ESP_ERR_NVS_NOT_FOUND)
        return false;
    if (err != ESP_OK || length != sizeof(*block) || !valid(block, slot)) {
        ++store->read_errors;
        return false;
    }
    return true;
}
static void start_block(diag_store_t *store, uint64_t sequence, const char *firmware) {
    memset(&store->current, 0, sizeof(store->current));
    store->current.magic = DIAG_MAGIC;
    store->current.format = DIAG_FORMAT;
    store->current.sequence = sequence;
    // Firmware labels are copied into a fixed, JSON-safe field.
    for (size_t i = 0; i < 15 && firmware[i]; ++i) {
        char c = firmware[i];
        store->current.firmware[i] = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                                             (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_'
                                         ? c
                                         : '_';
    }
    store->saved_count = 0;
}
bool diag_store_open(diag_store_t *store, const char *firmware) {
    memset(store, 0, sizeof(*store));
    start_block(store, 1, firmware);
    store->boot = 1;
    if (nvs_open("paper_diag", NVS_READWRITE, &store->handle) != ESP_OK)
        return false;
    diag_block_t block;
    uint64_t highest = 0;
    for (unsigned slot = 0; slot < DIAG_BLOCK_COUNT; ++slot) {
        if (read_block(store, slot, &block) && block.sequence > highest) {
            highest = block.sequence;
            store->current = block;
        }
    }
    uint32_t previous_boot = 0;
    size_t length = sizeof(previous_boot);
    esp_err_t err = nvs_get_blob(store->handle, "boot", &previous_boot, &length);
    if (err != ESP_ERR_NVS_NOT_FOUND && (err != ESP_OK || length != sizeof(previous_boot)))
        goto failed;
    store->boot = previous_boot + 1;
    if (!store->boot || nvs_set_blob(store->handle, "boot", &store->boot, sizeof(store->boot)) != ESP_OK ||
        nvs_commit(store->handle) != ESP_OK)
        goto failed;
    if (highest && store->current.count < DIAG_RECORDS_PER_BLOCK &&
        strncmp(store->current.firmware, firmware, sizeof(store->current.firmware)) == 0) {
        store->saved_count = store->current.count;
    } else {
        start_block(store, highest + 1, firmware);
    }
    store->ready = true;
    return true;
failed:
    nvs_close(store->handle);
    start_block(store, highest + 1, firmware);
    return false;
}
bool diag_store_flush(diag_store_t *store) {
    if (store->saved_count == store->current.count)
        return true;
    if (!store->ready)
        return false;
    char key[8];
    key_for((unsigned)((store->current.sequence - 1) % DIAG_BLOCK_COUNT), key);
    store->current.crc = crc(&store->current);
    if (nvs_set_blob(store->handle, key, &store->current, sizeof(store->current)) != ESP_OK ||
        nvs_commit(store->handle) != ESP_OK)
        return false;
    store->saved_count = store->current.count;
    return true;
}
bool diag_store_append(diag_store_t *store, const diag_record_t *record) {
    if (store->current.count == DIAG_RECORDS_PER_BLOCK) {
        if (store->saved_count != store->current.count)
            return false;
        char firmware[16];
        memcpy(firmware, store->current.firmware, sizeof(firmware));
        start_block(store, store->current.sequence + 1, firmware);
    }
    store->current.records[store->current.count++] = *record;
    return true;
}
static int compare_blocks(const void *a, const void *b) {
    uint64_t x = ((const diag_block_t *)a)->sequence, y = ((const diag_block_t *)b)->sequence;
    return x < y ? -1 : x > y;
}
size_t diag_store_snapshot(diag_store_t *store, diag_block_t blocks[DIAG_BLOCK_COUNT]) {
    size_t count = 0;
    unsigned current_slot = (unsigned)((store->current.sequence - 1) % DIAG_BLOCK_COUNT);
    for (unsigned slot = 0; slot < DIAG_BLOCK_COUNT; ++slot) {
        if (slot == current_slot && store->current.count) {
            blocks[count++] = store->current;
        } else if (store->ready && read_block(store, slot, &blocks[count])) {
            ++count;
        }
    }
    qsort(blocks, count, sizeof(*blocks), compare_blocks);
    return count;
}

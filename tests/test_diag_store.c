#define NVS_MEM_MAX 128
#define NVS_MEM_VALUE_MAX 1024
#include "../components/pgpemu/src/pc/stubs/nvs_mem.h"
#include "../main/diag_store.c"
#include <assert.h>

static diag_block_t snapshot[DIAG_BLOCK_COUNT];
static diag_record_t record_for(diag_store_t *store, uint32_t number) {
    return (diag_record_t){.ms = UINT64_C(5000000000) + number,
                           .boot = store->boot,
                           .event = 5,
                           .conn = 7,
                           .a = number,
                           .b = 42};
}
static void append(diag_store_t *store, uint32_t number) {
    if (store->current.count == DIAG_RECORDS_PER_BLOCK)
        assert(diag_store_flush(store));
    diag_record_t record = record_for(store, number);
    assert(diag_store_append(store, &record));
}
static unsigned total(size_t blocks) {
    unsigned result = 0;
    for (size_t i = 0; i < blocks; ++i)
        result += snapshot[i].count;
    return result;
}
static void test_restart_and_pending_snapshot(void) {
    nvs_mem_reset();
    diag_store_t store;
    assert(diag_store_open(&store, "0.5.0"));
    assert(store.boot == 1);
    append(&store, 10);
    assert(diag_store_flush(&store));
    append(&store, 11);
    assert(total(diag_store_snapshot(&store, snapshot)) == 2);
    assert(snapshot[0].records[1].ms == UINT64_C(5000000011));
    nvs_close(store.handle); // Sudden power loss: the second record was never saved.
    assert(diag_store_open(&store, "0.5.0"));
    assert(store.boot == 2);
    assert(total(diag_store_snapshot(&store, snapshot)) == 1);
    append(&store, 12);
    assert(diag_store_flush(&store));
    nvs_close(store.handle);
    assert(diag_store_open(&store, "0.6.0"));
    append(&store, 13);
    assert(diag_store_flush(&store));
    size_t blocks = diag_store_snapshot(&store, snapshot);
    assert(blocks == 2 && total(blocks) == 3);
    assert(!strcmp(snapshot[0].firmware, "0.5.0"));
    assert(snapshot[0].records[0].boot == 1 && snapshot[0].records[1].boot == 2);
    assert(!strcmp(snapshot[1].firmware, "0.6.0") && snapshot[1].records[0].boot == 3);
    nvs_close(store.handle);
}
static void test_ring_wrap_and_other_namespaces(void) {
    nvs_mem_reset();
    nvs_handle_t credentials;
    assert(nvs_open("pgpsecret", NVS_READWRITE, &credentials) == ESP_OK);
    assert(nvs_set_u8(credentials, "sentinel", 99) == ESP_OK);
    diag_store_t store;
    assert(diag_store_open(&store, "0.5.0"));
    for (uint32_t i = 0; i < DIAG_CAPACITY + 7; ++i)
        append(&store, i);
    assert(diag_store_flush(&store));
    nvs_close(store.handle);
    assert(diag_store_open(&store, "0.5.0"));
    size_t blocks = diag_store_snapshot(&store, snapshot);
    assert(blocks == DIAG_BLOCK_COUNT);
    assert(total(blocks) == DIAG_CAPACITY - DIAG_RECORDS_PER_BLOCK + 7);
    uint32_t expected = DIAG_RECORDS_PER_BLOCK;
    for (size_t i = 0; i < blocks; ++i)
        for (uint32_t j = 0; j < snapshot[i].count; ++j)
            assert(snapshot[i].records[j].a == expected++);
    uint8_t value = 0;
    assert(nvs_get_u8(credentials, "sentinel", &value) == ESP_OK && value == 99);
    nvs_close(credentials);
    nvs_close(store.handle);
}
static void test_failed_write_retry_and_full_block(void) {
    nvs_mem_reset();
    diag_store_t store;
    assert(diag_store_open(&store, "0.5.0"));
    for (uint32_t i = 0; i < DIAG_RECORDS_PER_BLOCK; ++i)
        append(&store, i);
    diag_record_t next = record_for(&store, 100);
    assert(!diag_store_append(&store, &next));
    nvs_mem_fail_set = 1;
    assert(!diag_store_flush(&store));
    assert(store.saved_count == 0 && store.current.count == DIAG_RECORDS_PER_BLOCK);
    nvs_mem_fail_commit = 1;
    assert(!diag_store_flush(&store));
    nvs_mem_fail_commit = 0;
    assert(diag_store_flush(&store));
    assert(diag_store_append(&store, &next));
    assert(total(diag_store_snapshot(&store, snapshot)) == DIAG_RECORDS_PER_BLOCK + 1);
    nvs_close(store.handle);
}
static void test_corrupt_or_truncated_block(void) {
    nvs_mem_reset();
    diag_store_t store;
    assert(diag_store_open(&store, "0.5.0"));
    for (uint32_t i = 0; i < DIAG_RECORDS_PER_BLOCK + 1; ++i)
        append(&store, i);
    assert(diag_store_flush(&store));
    uint8_t truncated[3] = {1, 2, 3};
    assert(nvs_set_blob(store.handle, "b00", truncated, sizeof(truncated)) == ESP_OK);
    nvs_close(store.handle);
    assert(diag_store_open(&store, "0.5.0"));
    assert(store.read_errors == 1);
    assert(total(diag_store_snapshot(&store, snapshot)) == 1);
    diag_block_t corrupted = store.current;
    corrupted.records[0].a ^= 1; // Same length, wrong checksum.
    assert(nvs_set_blob(store.handle, "b01", &corrupted, sizeof(corrupted)) == ESP_OK);
    nvs_close(store.handle);
    assert(diag_store_open(&store, "0.5.0"));
    assert(store.read_errors == 2);
    assert(diag_store_snapshot(&store, snapshot) == 0);
    nvs_close(store.handle);
}
int main(void) {
    test_restart_and_pending_snapshot();
    test_ring_wrap_and_other_namespaces();
    test_failed_write_retry_and_full_block();
    test_corrupt_or_truncated_block();
    puts("diagnostic journal: persistence, rollover, retry, and corruption checks passed");
}

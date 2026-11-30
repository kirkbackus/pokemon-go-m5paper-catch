// Lifetime persistence over real config storage and the known-device lifecycle, with NVS failures.
#ifndef ESP_PLATFORM
#define CONFIG_BT_ACL_CONNECTIONS 4
#define CONFIG_BT_SMP_MAX_BONDS 15
#include "../pgp_handshake_multi.h"
#include "../stats.h"
#include "nvs_mem.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static client_state_t clients[CONFIG_BT_ACL_CONNECTIONS];
static bool live[CONFIG_BT_ACL_CONNECTIONS];
int get_max_connections(void) { return CONFIG_BT_ACL_CONNECTIONS; }
client_state_t *get_client_state_entry_by_idx(int slot) {
    return slot >= 0 && slot < get_max_connections() && live[slot] ? &clients[slot] : NULL;
}
client_state_t *get_client_state_entry(uint16_t conn) { return get_client_state_entry_by_idx(conn); }
int get_client_slot_by_bda(esp_bd_addr_t bda) {
    for (int i = 0; i < get_max_connections(); ++i)
        if (live[i] && !memcmp(clients[i].remote_bda, bda, sizeof(esp_bd_addr_t)))
            return i;
    return -1;
}
client_state_t *get_client_state_entry_by_bda(esp_bd_addr_t bda) {
    int slot = get_client_slot_by_bda(bda);
    return slot >= 0 ? &clients[slot] : NULL;
}
int esp_ble_remove_bond_device(unsigned char *bda) {
    (void)bda;
    return ESP_OK;
}
bool stats_get_for_conn(uint16_t conn, Stats *out) {
    (void)conn;
    (void)out;
    return false;
}
#include "../config_storage.c"
#include "../known_devices.c"
#include "../lifetime_stats.c"
#include "../nvs_helper.c"
#include "../settings.c"

static void address(esp_bd_addr_t bda, uint8_t phone) {
    const esp_bd_addr_t base = {1, 2, 3, 4, 5, phone};
    memcpy(bda, base, sizeof(base));
}
static void reset_test(void) {
    nvs_mem_reset();
    memset(entries, 0, sizeof(entries));
    memset(clients, 0, sizeof(clients));
    memset(live, 0, sizeof(live));
    known_devices_init();
}
static void connect_phone(unsigned slot, uint8_t phone) {
    assert(!live[slot]);
    memset(&clients[slot], 0, sizeof(clients[slot]));
    clients[slot].conn_id = slot;
    clients[slot].cert_state = PGP_CERT_DONE;
    address(clients[slot].remote_bda, phone);
    live[slot] = true;
    known_devices_touch(clients[slot].remote_bda);
}
static void disconnect_phone(unsigned slot, bool fail_save) {
    if (fail_save)
        nvs_mem_fail_set = 1;
    lifetime_stats_release(slot);
    live[slot] = false;
}
static void check_caught(uint8_t phone, uint32_t want, bool want_connected) {
    esp_bd_addr_t bda;
    address(bda, phone);
    uint32_t total[LIFETIME_STAT_COUNT];
    uint16_t session[LIFETIME_STAT_COUNT];
    bool connected;
    lifetime_stats_get(bda, total, session, &connected);
    assert(total[LIFETIME_CAUGHT] == want && connected == want_connected);
}

static void test_failed_disconnect_write_survives_connection_id_reuse(void) {
    reset_test();
    connect_phone(0, 1);
    lifetime_stats_add(0, LIFETIME_CAUGHT);
    disconnect_phone(0, true);
    check_caught(1, 1, false);
    connect_phone(0, 2);
    lifetime_stats_add(0, LIFETIME_CAUGHT);
    lifetime_stats_add(0, LIFETIME_CAUGHT);
    check_caught(1, 1, false);
    check_caught(2, 2, true);
    lifetime_stats_flush_all();
    memset(entries, 0, sizeof(entries)); // Simulate losing the RAM cache after successful retries.
    check_caught(1, 1, false);
    check_caught(2, 2, true);
}

static void test_reconnecting_phone_keeps_pending_totals(void) {
    reset_test();
    connect_phone(0, 1);
    lifetime_stats_add(0, LIFETIME_CAUGHT);
    disconnect_phone(0, true);
    connect_phone(2, 1);
    lifetime_stats_add(2, LIFETIME_CAUGHT);
    check_caught(1, 2, true);
    disconnect_phone(2, false);
    memset(entries, 0, sizeof(entries));
    check_caught(1, 2, false);
}

static void test_pending_totals_cover_all_remembered_phones(void) {
    reset_test();
    for (unsigned phone = 1; phone <= KNOWN_DEVICES_MAX; ++phone) {
        connect_phone(0, phone);
        lifetime_stats_add(0, LIFETIME_CAUGHT);
        disconnect_phone(0, true);
    }
    for (unsigned phone = 1; phone <= KNOWN_DEVICES_MAX; ++phone)
        check_caught(phone, 1, false);
    lifetime_stats_flush_all();
    memset(entries, 0, sizeof(entries));
    for (unsigned phone = 1; phone <= KNOWN_DEVICES_MAX; ++phone)
        check_caught(phone, 1, false);
}

static void test_forget_and_eviction_cannot_restore_pending_totals(void) {
    reset_test();
    connect_phone(0, 1);
    lifetime_stats_add(0, LIFETIME_CAUGHT);
    disconnect_phone(0, true);
    esp_bd_addr_t first;
    address(first, 1);
    assert(known_devices_forget(first) == KNOWN_DEVICES_OK);
    lifetime_stats_flush_all();
    connect_phone(0, 1);
    lifetime_stats_add(0, LIFETIME_CAUGHT);
    check_caught(1, 1, true); // Forgotten pending catch was discarded.
    disconnect_phone(0, true);
    for (unsigned phone = 2; phone <= KNOWN_DEVICES_MAX + 1; ++phone) {
        connect_phone(0, phone);
        disconnect_phone(0, false);
    }
    assert(!known_devices_contains(first));
    lifetime_stats_flush_all();
    check_caught(1, 0, false);
}

static void test_many_failed_flushes_keep_totals_and_reset_clears_pending(void) {
    reset_test();
    connect_phone(0, 1);
    for (unsigned i = 0; i < 300; ++i) {
        nvs_mem_fail_set = 1;
        lifetime_stats_add(0, LIFETIME_CAUGHT);
    }
    nvs_mem_fail_set = 0;
    disconnect_phone(0, true);
    check_caught(1, 300, false);
    esp_bd_addr_t first;
    address(first, 1);
    assert(lifetime_stats_reset(first));
    lifetime_stats_flush_all();
    check_caught(1, 0, false);
}

static void test_failed_eviction_preserves_pending_totals_and_cache_capacity(void) {
    reset_test();
    for (unsigned phone = 1; phone <= KNOWN_DEVICES_MAX; ++phone) {
        connect_phone(0, phone);
        lifetime_stats_add(0, LIFETIME_CAUGHT);
        disconnect_phone(0, true);
    }
    nvs_mem_fail_commit = 1;
    connect_phone(0, KNOWN_DEVICES_MAX + 1);
    esp_bd_addr_t oldest, incoming;
    address(oldest, 1);
    address(incoming, KNOWN_DEVICES_MAX + 1);
    assert(known_devices_contains(oldest) && !known_devices_contains(incoming));
    for (unsigned phone = 1; phone <= KNOWN_DEVICES_MAX; ++phone)
        check_caught(phone, 1, false);

    nvs_mem_fail_commit = 0;
    known_devices_touch(incoming);
    assert(!known_devices_contains(oldest) && known_devices_contains(incoming));
    lifetime_stats_add(0, LIFETIME_CAUGHT);
    check_caught(KNOWN_DEVICES_MAX + 1, 1, true);
    disconnect_phone(0, false);
    lifetime_stats_flush_all();
    memset(entries, 0, sizeof(entries));
    check_caught(1, 0, false);
    for (unsigned phone = 2; phone <= KNOWN_DEVICES_MAX + 1; ++phone)
        check_caught(phone, 1, false);
}

static void test_failed_forget_preserves_pending_totals_until_successful_retry(void) {
    reset_test();
    connect_phone(0, 1);
    lifetime_stats_add(0, LIFETIME_CAUGHT);
    disconnect_phone(0, true);
    esp_bd_addr_t first;
    address(first, 1);
    nvs_mem_fail_commit = 1;
    assert(known_devices_forget(first) == KNOWN_DEVICES_INTERNAL);
    check_caught(1, 1, false);
    nvs_mem_fail_commit = 0;
    assert(known_devices_forget(first) == KNOWN_DEVICES_OK);
    lifetime_stats_flush_all();
    check_caught(1, 0, false);
    connect_phone(0, 1);
    lifetime_stats_add(0, LIFETIME_CAUGHT);
    check_caught(1, 1, true);
}

int main(void) {
    test_failed_disconnect_write_survives_connection_id_reuse();
    test_reconnecting_phone_keeps_pending_totals();
    test_pending_totals_cover_all_remembered_phones();
    test_forget_and_eviction_cannot_restore_pending_totals();
    test_many_failed_flushes_keep_totals_and_reset_clears_pending();
    test_failed_eviction_preserves_pending_totals_and_cache_capacity();
    test_failed_forget_preserves_pending_totals_until_successful_retry();
    puts("test_lifetime_stats: all passed");
    return 0;
}
#endif

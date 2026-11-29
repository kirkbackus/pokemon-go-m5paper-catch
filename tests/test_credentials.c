// Exercise the application loader over the real credential store and an in-memory NVS.
#include "../components/pgpemu/src/config_secrets.c"
#include "../components/pgpemu/src/nvs_helper.c"
#include "../components/pgpemu/src/secrets.c"
#include "../main/paper_credentials.c"
#include "nvs_mem.h"
#include <assert.h>
#include <stdio.h>

static void test_blank_device_uses_public_default_without_writing_nvs(void) {
    nvs_mem_reset();
    assert(init_secrets_partition());
    assert(paper_load_credentials() == PAPER_IDENTITY_SHARED);
    assert(PGP_VALID());
    assert(strcmp(PGP_CLONE_NAME, "PaperCatch") == 0);
    assert(memcmp(PGP_MAC, SHARED_GO_PLUS_MAC, sizeof(PGP_MAC)) == 0);
    assert(memcmp(PGP_DEVICE_KEY, SHARED_GO_PLUS_KEY, sizeof(PGP_DEVICE_KEY)) == 0);
    assert(memcmp(PGP_BLOB, SHARED_GO_PLUS_BLOB, sizeof(PGP_BLOB)) == 0);
    char name[16];
    uint8_t mac[6], key[16], blob[256];
    assert(!read_secrets(name, mac, key, blob)); // Runtime fallback never provisions or erases NVS.
    memset(PGP_MAC, 0, sizeof(PGP_MAC));
    assert(paper_load_credentials() == PAPER_IDENTITY_SHARED && PGP_VALID()); // Next boot also works.
}
static void test_stored_identity_has_precedence_and_is_not_modified(void) {
    nvs_mem_reset();
    const uint8_t mac[6] = {0x02, 0x11, 0x22, 0x33, 0x44, 0x55};
    uint8_t key[16], blob[256];
    memset(key, 0x42, sizeof(key));
    memset(blob, 0x53, sizeof(blob));
    assert(write_secrets("Personal", mac, key, blob));
    assert(paper_load_credentials() == PAPER_IDENTITY_STORED);
    assert(strcmp(PGP_CLONE_NAME, "Personal") == 0);
    assert(memcmp(PGP_MAC, mac, sizeof(mac)) == 0);
    assert(memcmp(PGP_DEVICE_KEY, key, sizeof(key)) == 0);
    assert(memcmp(PGP_BLOB, blob, sizeof(blob)) == 0);
    char name[16];
    uint8_t stored_mac[6], stored_key[16], stored_blob[256];
    assert(read_secrets(name, stored_mac, stored_key, stored_blob));
    assert(strcmp(name, "Personal") == 0 && memcmp(stored_mac, mac, sizeof(mac)) == 0);
    assert(memcmp(stored_key, key, sizeof(key)) == 0 && memcmp(stored_blob, blob, sizeof(blob)) == 0);
    // Removing the override restores the bundled default without another import.
    assert(reset_secrets());
    assert(paper_load_credentials() == PAPER_IDENTITY_SHARED);
}
static void test_incomplete_identity_does_not_mix_public_and_private_fields(void) {
    nvs_mem_reset();
    nvs_handle_t handle;
    const uint8_t private_mac[6] = {0x02, 1, 2, 3, 4, 5};
    assert(nvs_open("pgpsecret", NVS_READWRITE, &handle) == ESP_OK);
    assert(nvs_set_str(handle, "name", "Partial") == ESP_OK);
    assert(nvs_set_blob(handle, "mac", private_mac, sizeof(private_mac)) == ESP_OK);
    nvs_close(handle);
    memset(PGP_DEVICE_KEY, 0xCC, sizeof(PGP_DEVICE_KEY));
    memset(PGP_BLOB, 0xDD, sizeof(PGP_BLOB));
    assert(paper_load_credentials() == PAPER_IDENTITY_SHARED);
    assert(strcmp(PGP_CLONE_NAME, "PaperCatch") == 0);
    assert(memcmp(PGP_MAC, SHARED_GO_PLUS_MAC, sizeof(PGP_MAC)) == 0);
    assert(memcmp(PGP_DEVICE_KEY, SHARED_GO_PLUS_KEY, sizeof(PGP_DEVICE_KEY)) == 0);
    assert(memcmp(PGP_BLOB, SHARED_GO_PLUS_BLOB, sizeof(PGP_BLOB)) == 0);
    assert(nvs_open("pgpsecret", NVS_READONLY, &handle) == ESP_OK);
    uint8_t still_stored[6];
    size_t size = sizeof(still_stored);
    assert(nvs_get_blob(handle, "mac", still_stored, &size) == ESP_OK);
    assert(memcmp(still_stored, private_mac, sizeof(still_stored)) == 0);
    nvs_close(handle);
}
int main(void) {
    test_blank_device_uses_public_default_without_writing_nvs();
    test_stored_identity_has_precedence_and_is_not_modified();
    test_incomplete_identity_does_not_mix_public_and_private_fields();
    puts("Application credential loading passed");
    return 0;
}

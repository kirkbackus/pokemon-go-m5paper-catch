#include "paper_credentials.h"
#include "config_secrets.h"
#include "secrets.h"
#include "shared_go_plus.h"
#include <string.h>

_Static_assert(sizeof(SHARED_GO_PLUS_NAME) == sizeof(PGP_CLONE_NAME), "Identity name size");
_Static_assert(sizeof(SHARED_GO_PLUS_MAC) == sizeof(PGP_MAC), "Identity MAC size");
_Static_assert(sizeof(SHARED_GO_PLUS_KEY) == sizeof(PGP_DEVICE_KEY), "Identity key size");
_Static_assert(sizeof(SHARED_GO_PLUS_BLOB) == sizeof(PGP_BLOB), "Identity blob size");

paper_identity_source_t paper_load_credentials(void) {
    if (read_secrets(PGP_CLONE_NAME, PGP_MAC, PGP_DEVICE_KEY, PGP_BLOB) && PGP_VALID())
        return PAPER_IDENTITY_STORED;

    // Runtime fallback only: never replace a user's stored identity or write NVS.
    memcpy(PGP_CLONE_NAME, SHARED_GO_PLUS_NAME, sizeof(PGP_CLONE_NAME));
    memcpy(PGP_MAC, SHARED_GO_PLUS_MAC, sizeof(PGP_MAC));
    memcpy(PGP_DEVICE_KEY, SHARED_GO_PLUS_KEY, sizeof(PGP_DEVICE_KEY));
    memcpy(PGP_BLOB, SHARED_GO_PLUS_BLOB, sizeof(PGP_BLOB));
    return PAPER_IDENTITY_SHARED;
}

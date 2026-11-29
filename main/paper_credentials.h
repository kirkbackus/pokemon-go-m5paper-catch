#pragma once

typedef enum { PAPER_IDENTITY_STORED, PAPER_IDENTITY_SHARED } paper_identity_source_t;

// Call after init_secrets_partition(). Stored identities win; no NVS writes occur.
paper_identity_source_t paper_load_credentials(void);

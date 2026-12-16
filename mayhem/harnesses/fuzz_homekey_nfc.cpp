// HomeKey NFC authentication (ddk::homekey::make_profile) against fuzzed card responses: SELECT/FCI
// validation, AUTH0/AUTH1 response parsing (HKFastAuth, HKStandardAuth), the attestation exchange
// (AttestationAuth: NDEF + CBOR/COSE), APDU chaining. See nfc_flow.h for the input layout.
#include "nfc_flow.h"
#include "ddk/homekey/ProfileFactory.h"

static fuzz::Store g_base;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
    fuzz::init();
    fuzz::provision(g_base);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz::rng_reset();
    fuzz::Store store = g_base;  // the flow may update endpoints; start each input from the same store
    fuzz::Reader in(data, size);
    ddk::SessionConfig cfg;
    uint8_t c = in.byte();
    cfg.target_flow = static_cast<ddk::Flow>(c % 3);  // Fast / Standard / attestation (StepUp)
    fuzz::run_nfc_flow(ddk::homekey::make_profile(), store, cfg, in);
    return 0;
}

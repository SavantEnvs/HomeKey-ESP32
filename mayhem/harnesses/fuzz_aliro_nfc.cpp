// Aliro NFC authentication (ddk::aliro::make_profile) against fuzzed endpoint responses: SELECT/FCI
// BER-TLV validation, AUTH0/AUTH1 parsing (AliroFastAuth, AliroStdAuth), step-up ENVELOPE/CBOR
// (AliroStepUp), GCM secure channel, APDU chaining. See nfc_flow.h for the input layout; the config
// byte picks the flow, the step-up fallback and the step-up scopes.
#include "nfc_flow.h"
#include "ddk/aliro/ProfileFactory.h"

static fuzz::Store g_base;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
    fuzz::init();
    fuzz::provision(g_base, 16);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz::rng_reset();
    fuzz::Store store = g_base;
    fuzz::Reader in(data, size);
    ddk::SessionConfig cfg;
    uint8_t c = in.byte();
    cfg.target_flow = static_cast<ddk::Flow>(c % 3);
    cfg.step_up_standard_fail = (c & 0x04) != 0;
    cfg.authentication_policy = (c & 0x08) ? 0x02 : 0x01;
    if (c & 0x10) cfg.step_up_scopes = std::map<std::string, bool>{{"matter1", true}};
    fuzz::run_nfc_flow(ddk::aliro::make_profile(), store, cfg, in);
    return 0;
}

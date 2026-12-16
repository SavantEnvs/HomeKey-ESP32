// COSE_Sign1 (priv/CoseSign1.h): the issuerAuth parser the Aliro step-up and HomeKey attestation
// flows apply to device-supplied documents, plus signature-structure building and verification
// (ES256 and Ed25519) of whatever parses.
#include "fuzz_common.h"
#include "CoseSign1.h"

static std::vector<uint8_t> g_p256_pub, g_ed_pub;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
    fuzz::init();
    std::vector<uint8_t> priv;
    fuzz::p256_key(priv, g_p256_pub);
    g_ed_pub = fuzz::fixed_bytes(32, 0x20);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz::rng_reset();
    auto parsed = CoseSign1::parse(ddk::span<const uint8_t>(data, size));
    if (!parsed) return 0;
    auto sig = CoseSign1::build_sig_structure(parsed->protected_headers_encoded, {}, parsed->payload);
    (void)sig;
    CoseSign1::verify(*parsed, g_p256_pub);
    CoseSign1::verify(*parsed, CoseAlgorithm::Ed25519, g_ed_pub);
    return 0;
}

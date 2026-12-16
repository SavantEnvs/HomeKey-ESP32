// HomeKit NFC-access control point (HK_HomeKit::processResult): the TLV8 a HomeKit controller writes
// (main/HKServices.cpp) — reader key get/set/remove, device credential provision/remove. The input
// is split into up to four requests run in order against one store, so a provisioned issuer can be
// read or removed by a later request in the same input; the store is reset for every input.
#include "fuzz_common.h"
#include "HK_HomeKit.h"

static fuzz::Store g_base;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
    fuzz::init();
    fuzz::provision(g_base);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz::rng_reset();
    fuzz::Store store = g_base;
    fuzz::Reader in(data, size);
    std::vector<uint8_t> tlv;
    for (int i = 0; i < 4 && in.next(tlv); ++i) {
        HK_HomeKit hk(store, [] {}, tlv);
        std::vector<uint8_t> out = hk.processResult();
        (void)out;
    }
    return 0;
}

// NDEF message parser (priv/ndef.h): card-supplied attestation data in the HomeKey flow. Unpacks the
// records, looks up the device-engagement record and re-packs what was parsed.
#include "fuzz_common.h"
#include "ndef.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
    fuzz::init();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    std::vector<unsigned char> buf(data, data + size);
    NDEFMessage msg(buf.data(), buf.size());
    auto records = msg.unpack();
    msg.findType("iso.org:18013:deviceengagement");
    msg.findType("iso.org:18013:nfc");
    if (!records.empty()) {
        NDEFMessage again(buf.data(), buf.size());
        again.unpack();
        auto packed = again.pack();
        (void)packed;
    }
    return 0;
}

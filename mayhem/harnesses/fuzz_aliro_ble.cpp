// Aliro over BLE (ddk::aliro::BleFlow::run): L2CAP SDU framing and message decoding (BleTransport,
// BleMessages), Initiate Access Protocol, the NFC-equivalent ladder carried in BLE messages, BLE
// message security and the post-AP serving loop. The fake link hands the flow one length-prefixed
// SDU per recv_sdu() call (fuzz_common.h Reader) and reports the connection closed once the input
// is used up; it never waits, whatever timeout the flow asks for. The first byte picks the flow
// options.
#include <memory>

#include "fuzz_common.h"
#include "ddk/aliro/BleFlow.h"
#include "ddk/transport/BleLink.h"

namespace {

class FuzzLink : public ddk::BleLink {
public:
    explicit FuzzLink(fuzz::Reader &in) : in_(in) {}
    size_t max_sdu_size() const override { return 512; }
    bool send_sdu(ddk::span<const uint8_t>) override { return open_; }
    bool recv_sdu(std::vector<uint8_t> &sdu, uint32_t) override {
        if (!open_ || !in_.next(sdu)) { open_ = false; return false; }
        return true;
    }
    bool connected() const override { return open_; }
    void close() override { open_ = false; }
private:
    fuzz::Reader &in_;
    bool open_ = true;
};

fuzz::Store g_base;

}  // namespace

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
    fuzz::init();
    fuzz::provision(g_base, 16);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz::rng_reset();
    fuzz::Store store = g_base;
    fuzz::Reader in(data, size);
    uint8_t c = in.byte();
    ddk::aliro::BleFlowConfig cfg;
    cfg.ble_uwb_flow_supported = (c & 0x01) != 0;
    cfg.ble_only_flow_supported = (c & 0x02) != 0;
    cfg.features = (c >> 2) & 0x07;
    ddk::SessionConfig scfg;
    scfg.target_flow = (c & 0x20) ? ddk::Flow::Standard : ddk::Flow::Fast;
    auto link = std::make_shared<FuzzLink>(in);
    ddk::aliro::BleFlow flow(link, store, cfg);
    flow.set_callbacks({});
    auto outcome = flow.run(scfg);
    (void)outcome;
    return 0;
}

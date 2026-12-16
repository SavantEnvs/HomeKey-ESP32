// PN532 NFC frontend driver (components/pn532_cxx, used by main/Pn532Reader): frame, ACK, length and
// checksum parsing of what the chip sends back (Frontend::parseResponse, Transaction), and the
// per-command response handling. The fuzz input is the byte stream the chip returns; the commands
// are issued in the order the firmware uses them (begin, firmware version, SAM config, retries, poll
// for a target, exchange APDUs) until the stream runs out. The fake transport never waits.
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "pn532_cxx/pn532.hpp"
#include "pn532_cxx/transport.hpp"

namespace {

class FuzzTransport : public pn532::Transport {
public:
    FuzzTransport(const uint8_t *data, size_t size) : p_(data), end_(data + size) {}
    bool exhausted() const { return p_ >= end_; }
    void swReset() override {}
    void abort() override {}
    pn532::Transaction begin() override { return pn532::Transaction(*this, true); }
protected:
    pn532::Status writeChunk(pn532::span<const uint8_t>) override { return pn532::Status::SUCCESS; }
    bool waitReady(uint32_t) override { return !exhausted(); }
    pn532::Status prepareRead() override { return pn532::Status::SUCCESS; }
    pn532::Status readChunk(pn532::span<uint8_t> buffer) override {
        if (size_t(end_ - p_) < buffer.size()) { p_ = end_; return pn532::Status::TIMEOUT; }
        std::memcpy(buffer.data(), p_, buffer.size());
        p_ += buffer.size();
        return pn532::Status::SUCCESS;
    }
    void endTransaction() override {}
private:
    const uint8_t *p_;
    const uint8_t *end_;
};

}  // namespace

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
    if (!std::getenv("FUZZ_VERBOSE")) std::freopen("/dev/null", "w", stdout);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    FuzzTransport t(data, size);
    pn532::Frontend nfc(t);
    (void)nfc.begin();
    if (!t.exhausted()) (void)nfc.GetFirmwareVersion();
    if (!t.exhausted()) (void)nfc.SAMConfig();
    if (!t.exhausted()) (void)nfc.setPassiveActivationRetries(0x10);
    std::vector<uint8_t> uid;
    std::array<uint8_t, 2> sens{};
    uint8_t sel = 0;
    if (!t.exhausted()) (void)nfc.InListPassiveTarget(0x00, uid, sens, sel);
    std::vector<uint8_t> resp;
    static const uint8_t select_aid[] = {0x00, 0xA4, 0x04, 0x00, 0x07, 0xA0, 0x00, 0x00, 0x08, 0x58, 0x01, 0x01, 0x00};
    while (!t.exhausted()) {
        resp.clear();
        if (nfc.InDataExchange(pn532::span<const uint8_t>(select_aid, sizeof select_aid), resp) != pn532::Status::SUCCESS
            && !t.exhausted()) {
            resp.clear();
            (void)nfc.InCommunicateThru(pn532::span<const uint8_t>(select_aid, sizeof select_aid), resp);
        }
    }
    return 0;
}

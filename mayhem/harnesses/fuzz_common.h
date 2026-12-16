// Shared fuzz-harness helpers for the DigitalDoorKey targets.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include <sodium/core.h>
#include <sodium/randombytes.h>

#include "ddk/store/CredentialStore.h"
#include "ddk/store/ReaderIdentity.h"
#include "ddk/store/Issuer.h"

namespace fuzz {

// Deterministic randombytes: the library draws ephemeral keys, nonces and transaction ids from
// libsodium (CommonCryptoUtils::esp_rng, Session). A fixed generator, reset before every input,
// makes each input's result depend only on that input.
inline uint64_t g_rng_state = 0;
inline void rng_reset(uint64_t seed = 0x9E3779B97F4A7C15ull) { g_rng_state = seed; }
inline uint64_t rng_next() {
    uint64_t z = (g_rng_state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
inline const char *rng_name() { return "fuzz-deterministic"; }
inline uint32_t rng_random() { return static_cast<uint32_t>(rng_next()); }
inline void rng_buf(void *buf, size_t size) {
    auto *p = static_cast<uint8_t *>(buf);
    while (size) {
        uint64_t v = rng_next();
        size_t n = size < 8 ? size : 8;
        std::memcpy(p, &v, n);
        p += n;
        size -= n;
    }
}
inline randombytes_implementation g_rng_impl = {rng_name, rng_random, nullptr, nullptr, rng_buf, nullptr};

// Call once from LLVMFuzzerInitialize. The library logs every step with printf to stdout
// (priv/DDKLogging.h, non-ESP branch); stdout is sent to /dev/null so logging doesn't dominate
// the exec time. libFuzzer and the sanitizers report on stderr, which is untouched.
inline void init() {
    randombytes_set_implementation(&g_rng_impl);
    if (sodium_init() < 0) __builtin_trap();
    rng_reset();
    if (!std::getenv("FUZZ_VERBOSE")) std::freopen("/dev/null", "w", stdout);
}

// A CredentialStore that keeps what it is given, so provisioning requests take effect.
class Store : public ddk::CredentialStore {
public:
    ddk::ReaderIdentity identity;
    std::vector<ddk::Issuer> issuer_list;
    const ddk::ReaderIdentity &reader_identity() const override { return identity; }
    void provision_identity(const ddk::ReaderIdentity &id) override { identity = id; }
    ddk::span<ddk::Issuer> issuers() override { return issuer_list; }
    void save() override {}
};

// Splits the fuzz input into messages: each is a 2-byte big-endian length then that many bytes
// (truncated at the end of the input).
class Reader {
public:
    Reader(const uint8_t *data, size_t size) : p_(data), end_(data + size) {}
    bool empty() const { return p_ >= end_; }
    uint8_t byte() { return empty() ? 0 : *p_++; }
    bool next(std::vector<uint8_t> &out) {
        if (end_ - p_ < 2) return false;
        size_t n = (size_t(p_[0]) << 8) | p_[1];
        p_ += 2;
        if (n > size_t(end_ - p_)) n = size_t(end_ - p_);
        out.assign(p_, p_ + n);
        p_ += n;
        return true;
    }
private:
    const uint8_t *p_;
    const uint8_t *end_;
};

}  // namespace fuzz

#include "CommonCryptoUtils.h"

namespace fuzz {

inline std::vector<uint8_t> fixed_bytes(size_t n, uint8_t base) {
    std::vector<uint8_t> v(n);
    for (size_t i = 0; i < n; ++i) v[i] = static_cast<uint8_t>(base + i);
    return v;
}

// A P-256 key pair from the (deterministic) generator: {32-byte scalar, 65-byte SEC1 point}.
inline void p256_key(std::vector<uint8_t> &priv, std::vector<uint8_t> &pub) {
    auto [d, q] = CommonCryptoUtils::generateEphemeralKey();
    priv.assign(32, 0);
    if (d.size() <= 32) std::copy(d.begin(), d.end(), priv.end() - d.size());
    pub = q;
}

// A provisioned reader with one issuer and one endpoint, as the firmware has after HomeKit pairing.
// HomeKey reader identifiers are 8 bytes; Aliro requires 16-byte group/sub identifiers.
inline void provision(Store &s, size_t id_len = 8) {
    rng_reset(0x5EEDull);
    ddk::ReaderIdentity id;
    p256_key(id.private_key, id.public_key);
    id.public_key_x.assign(id.public_key.begin() + 1, id.public_key.begin() + 33);
    id.group_identifier = fixed_bytes(id_len, 0xA0);
    id.sub_identifier = fixed_bytes(id_len, 0xB0);
    s.identity = id;

    ddk::Issuer iss;
    iss.id = fixed_bytes(8, 0x10);
    iss.public_key = fixed_bytes(32, 0x20);
    ddk::Endpoint ep;
    std::vector<uint8_t> ep_priv;
    p256_key(ep_priv, ep.public_key);
    ep.public_key_x.assign(ep.public_key.begin() + 1, ep.public_key.begin() + 33);
    ep.id = fixed_bytes(6, 0x30);
    ep.persistent_key = fixed_bytes(32, 0xC0);
    iss.endpoints.push_back(ep);
    s.issuer_list.clear();
    s.issuer_list.push_back(iss);
}

}  // namespace fuzz

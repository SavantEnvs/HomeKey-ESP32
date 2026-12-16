// Drives a ddk::Profile over ddk::NfcChannel the way the firmware does (main/NfcManager.cpp runAuth):
// validate_select on the SELECT response, step() until Done/Failed, finalize, control_flow.
// Input: one config byte, then length-prefixed card responses (fuzz_common.h Reader): the first is
// the SELECT response, each later one answers the next APDU the reader sends.
#pragma once
#include <memory>

#include "fuzz_common.h"
#include "ddk/session/Profile.h"
#include "ddk/session/Session.h"
#include "ddk/transport/NfcChannel.h"

namespace fuzz {

inline void run_nfc_flow(std::unique_ptr<ddk::Profile> profile, Store &store, ddk::SessionConfig cfg,
                         Reader &in) {
    std::vector<uint8_t> select;
    if (!in.next(select)) return;
    auto channel = std::make_shared<ddk::NfcChannel>(
        [&in](std::vector<uint8_t> &, std::vector<uint8_t> &response) { return in.next(response); });
    ddk::Session session(channel, store, cfg);
    if (profile->validate_select(session, select) != ddk::FailureReason::None) return;
    auto state = ddk::FlowState::Selected;
    // Unbounded, as in the firmware: a step that never reaches Done/Failed is a hang worth reporting.
    while (state != ddk::FlowState::Done && state != ddk::FlowState::Failed)
        state = profile->step(session, state);
    auto outcome = profile->finalize(session);
    if (outcome) profile->control_flow(session, 0x01, 0x00);
    else profile->control_flow(session, 0x00, 0x00);
}

}  // namespace fuzz

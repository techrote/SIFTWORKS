// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <cstdint>
#include <vector>
namespace sift::plasma::processes {
// Qualitative 2-D sandbox. Integer cells/packets only, no physical units.
enum class BeamMode { Removal, TargetTransfer };
struct BeamControls {
    bool sourceOn=true, targetOn=true, facesSample=true;
    int tilt=0; // signed lattice drift, [-2,2]; one cell per four rows per unit
};
struct BeamLedger {
    std::uint64_t issued=0, removed=0, blocked=0, wall=0, escaped=0;
    std::uint64_t targetReleased=0, targetOff=0, targetEmpty=0, deposited=0;
    bool operator==(const BeamLedger&) const = default;
};
class BeamExchange {
public:
    BeamExchange(Section sample, BeamMode mode, std::uint64_t source,
                 std::vector<unsigned> targetColumns={});
    void advance(unsigned packets, BeamControls controls);
    const Section& reference()const{return start_;}
    const Section& section()const{return current_;}
    const std::vector<unsigned>& target()const{return target_;}
    const BeamLedger& ledger()const{return ledger_;}
    std::uint64_t remaining()const{return remaining_;}
    bool balanced()const;
private:
    Section start_,current_;
    BeamMode mode_;
    std::vector<unsigned> originalTarget_, target_;
    std::uint64_t source_,remaining_,cursor_=0;
    BeamLedger ledger_{};
    void sampleRay(int launch, BeamControls);
};
}

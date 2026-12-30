// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <algorithm>
#include <stdexcept>
namespace sift::plasma::processes {
struct PolishKnobs {
    unsigned supply=70;
    unsigned damageSensitivity=75; // virtual educational preference, not a wafer process setting
};
struct PolishLaw {
    Controls controls;
    SourceProfile transport; // intentionally matched between ordinary and selective cases
    std::array<unsigned,material_count> damageBonus{};
};
PolishLaw polishLaw(const PolishKnobs& knobs,bool selective=true);
unsigned localAcceptance(unsigned base,unsigned bonus,std::uint8_t severity);
// Engine owns canonical per-cell damage application. This only constructs its profile.
template<class P=SourceProfile> P canonicalPolishProfile(const PolishLaw& law) {
    P p=law.transport;
    p.damageBonus=law.damageBonus;
    if(!p.valid()) throw std::logic_error("invalid canonical polish profile");
    return p;
}
}

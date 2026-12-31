// SPDX-License-Identifier: GPL-3.0-only
#include "ppde.hpp"
namespace sift::plasma::processes {
unsigned localAcceptance(unsigned base,unsigned bonus,std::uint8_t severity) {
    if(base>100 || bonus>100) throw std::invalid_argument("invalid normalized acceptance");
    return std::min(100u,base+(bonus*severity+127u)/255u);
}
PolishLaw polishLaw(const PolishKnobs& k,bool selective) {
    if(k.supply>100 || k.damageSensitivity>100)
        throw std::invalid_argument("out of range polish controls");
    PolishLaw p;
    p.controls={Operation::Etch,k.supply,0,25};
    p.transport.packetsPerStep=128;
    p.transport.directFraction=65;
    p.transport.directSpread=8;
    p.transport.neutralSpread=55;
    p.transport.tilt=0;
    p.transport.etchYield.fill(0);
    const auto sic=static_cast<unsigned>(Material::SiC);
    p.transport.etchYield[sic]=18;
    p.transport.depositYield=0;
    p.damageBonus[sic]=selective?k.damageSensitivity:0;
    return p;
}
}

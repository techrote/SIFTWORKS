// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <span>
namespace sift::plasma::examples {
struct SiCTrial {
    Section section;
    std::vector<std::uint8_t> severity; // pending canonical Section::damage
};
SiCTrial polishedSiC(bool damaged=true,bool sealed=false);
struct DamageMetrics {
    std::uint64_t sicCells=0, damagedCells=0, severitySum=0;
    std::array<unsigned,4> depthBins{}; // depths below original local surface: 0,1-2,3-5,6+
    unsigned peakDepth=0, surfaceRange=0;
    bool operator==(const DamageMetrics&) const = default;
};
DamageMetrics damageMetrics(const SiCTrial& original,const Section& live,
                            std::span<const std::uint8_t> severity);
// Instantiated only when engine-owned Section supports evidence-bearing damage.
template<class S=Section> S canonicalSiC(bool damaged=true,bool sealed=false) {
    auto fixture=polishedSiC(damaged,sealed);
    S out=fixture.section;
    out.damage=std::move(fixture.severity);
    return out;
}
}

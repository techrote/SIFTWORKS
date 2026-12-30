// SPDX-License-Identifier: GPL-3.0-only
#include "sic_fixture.hpp"
#include <algorithm>
#include <stdexcept>
namespace sift::plasma::examples {
SiCTrial polishedSiC(bool damaged,bool sealed) {
    SiCTrial f;
    auto& s=f.section;
    s.width=96;s.height=42;s.specimen="SiC preparation witness";
    s.cells.assign(s.width*s.height,Material::Empty);
    f.severity.assign(s.cells.size(),0);
    for(int x=0;x<s.width;++x) {
        const int top=9+(x/9)%3; // deliberately varying original topography
        const int scar=2+(x*17%7)+(x/12)%3; // heterogeneous subsurface damage depth
        if(sealed) s.cells[s.width*4+x]=Material::Mask;
        for(int y=top;y<s.height;++y) {
            const auto i=y*s.width+x;
            s.cells[i]=Material::SiC;
            const int depth=y-top;
            if(damaged && depth<scar)
                f.severity[i]=static_cast<std::uint8_t>(255*(scar-depth)/scar);
        }
    }
    if(!s.valid()) throw std::logic_error("invalid SiC fixture");
    return f;
}
DamageMetrics damageMetrics(const SiCTrial& origin,const Section& live,
                            std::span<const std::uint8_t> severity) {
    const auto& old=origin.section;
    if(!old.valid() || !live.valid() || old.width!=live.width || old.height!=live.height ||
       origin.severity.size()!=old.cells.size() || severity.size()!=live.cells.size())
        throw std::invalid_argument("unaligned damage data");
    DamageMetrics out;
    int minTop=live.height,maxTop=0;
    for(int x=0;x<live.width;++x) {
        int originalTop=old.height,currentTop=live.height;
        for(int y=0;y<live.height;++y) {
            auto i=y*live.width+x;
            if(old.cells[i]==Material::SiC) originalTop=std::min(originalTop,y);
            if(live.cells[i]==Material::SiC) {
                currentTop=std::min(currentTop,y);++out.sicCells;
            }
            if(live.cells[i]==Material::SiC && old.cells[i]==Material::SiC &&
               severity[i]!=origin.severity[i])
                throw std::invalid_argument("retained damage changed without removal");
            if(severity[i]==0) continue;
            if(live.cells[i]!=Material::SiC || old.cells[i]!=Material::SiC ||
               severity[i]!=origin.severity[i])
                throw std::invalid_argument("unexpected damage change in etch-only witness");
            ++out.damagedCells;
            out.severitySum+=severity[i];
            const unsigned d=static_cast<unsigned>(y-originalTop);
            const unsigned bin=d==0?0:d<=2?1:d<=5?2:3;
            ++out.depthBins[bin];out.peakDepth=std::max(out.peakDepth,d);
        }
        minTop=std::min(minTop,currentTop);maxTop=std::max(maxTop,currentTop);
    }
    out.surfaceRange=static_cast<unsigned>(maxTop-minTop);
    return out;
}
}

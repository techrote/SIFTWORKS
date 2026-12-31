// SPDX-License-Identifier: GPL-3.0-only
#include "mesa_fixture.hpp"
#include <algorithm>
#include <stdexcept>

namespace sift::plasma::examples {
namespace {
unsigned id(Material m){return static_cast<unsigned>(m);}
bool open(Opening o,int x){return x>=o.begin && x<o.end;}
}
MesaFixture layeredMesa(bool sealed) {
    MesaFixture f;
    f.surfaceY=18; f.barrierBottomY=24;
    f.openings={Opening{16,30},Opening{55,81}};
    f.sealed=sealed;
    f.reference={96,58, sealed?"GaN/AlGaN masked mesa - sealed control":
                               "GaN/AlGaN masked mesa - numerical cells",
                std::vector<Material>(96*58,Material::Empty)};
    auto& s=f.reference;
    for(int y=f.surfaceY;y<s.height;++y)
        for(int x=0;x<s.width;++x)
            s.cells[y*s.width+x]=y<f.barrierBottomY?Material::AlGaN:Material::GaN;
    for(int y=f.surfaceY-1;y<f.surfaceY;++y)
        for(int x=0;x<s.width;++x)
            if(sealed || (!open(f.openings[0],x)&&!open(f.openings[1],x)))
                s.cells[y*s.width+x]=Material::Mask;
    return f;
}
MesaMetrics measureMesa(const MesaFixture& f,const Section& s) {
    const auto& r=f.reference;
    if(!r.valid() || !s.valid() || s.width!=r.width || s.height!=r.height ||
       s.specimen!=r.specimen || f.surfaceY<0 || f.surfaceY>=f.barrierBottomY ||
       f.barrierBottomY>s.height ||
       f.openings[0].begin<0 || f.openings[0].end<=f.openings[0].begin ||
       f.openings[1].begin<f.openings[0].end || f.openings[1].end<=f.openings[1].begin ||
       f.openings[1].end>s.width)
        throw std::invalid_argument("incompatible mesa measurement");
    MesaMetrics m; m.present=s.count();
    const auto partition=(f.openings[0].end+f.openings[1].begin)/2;
    for(int y=0;y<s.height;++y)
        for(int x=0;x<s.width;++x){
            const auto a=r.at(x,y), b=s.at(x,y);
            if(a!=b && b!=Material::Empty) throw std::invalid_argument("mesa measurement requires etch-only geometry");
            if((a==Material::Mask)!=(b==Material::Mask)) ++m.maskChanged;
            if(a!=Material::Empty&&a!=Material::Mask&&b==Material::Empty){
                ++m.removed[id(a)];
                if(f.sealed || (!open(f.openings[0],x)&&!open(f.openings[1],x))) ++m.underMaskRemoved;
            }
        }
    for(unsigned i=0;i<2;++i){
        auto& q=m.features[i]; q.opening=f.openings[i];
        const auto range=i==0?Opening{0,partition}:Opening{partition,s.width};
        for(int x=q.opening.begin;x<q.opening.end;++x){
            int depth=0;
            while(f.surfaceY+depth<s.height && s.at(x,f.surfaceY+depth)==Material::Empty) ++depth;
            q.exposedDepthSum+=static_cast<unsigned>(depth);
            q.deepestRecess=std::max(q.deepestRecess,static_cast<unsigned>(depth));
            if(depth>=f.barrierBottomY-f.surfaceY) ++q.clearedBarrierColumns;
        }
        for(int y=f.surfaceY;y<s.height;++y){
            unsigned best=0, run=0;
            for(int x=range.begin;x<range.end;++x){
                const auto a=r.at(x,y),b=s.at(x,y);
                if(a!=Material::Empty&&a!=Material::Mask&&b==Material::Empty)best=std::max(best,++run);
                else run=0;
            }
            q.largestRemovedSpanByDepth.push_back(best);
        }
    }
    return m;
}
} // namespace sift::plasma::examples

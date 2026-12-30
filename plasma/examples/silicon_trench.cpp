// SPDX-License-Identifier: GPL-3.0-only
#include "silicon_trench.hpp"
#include <algorithm>
#include <stdexcept>
namespace sift::plasma::examples {
TrenchFixture siliconTrenches(bool sealed){
    constexpr int w=84,h=70,s=13;
    TrenchFixture f{{w,h,"Si paired-trench numerical specimen",std::vector<Material>(w*h,Material::Empty)},s,39,{{{14,24},{49,69}}}};
    for(int y=s;y<h;++y)for(int x=0;x<w;++x)f.section.cells[y*w+x]=Material::Si;
    for(int x=0;x<w;++x){
        bool gap=false;
        for(auto a:f.openings)gap|=x>=a.left&&x<a.right;
        if(sealed||!gap) f.section.cells[(s-1)*w+x]=Material::Mask;
    }
    return f;
}
TrenchMetrics measureTrenches(const TrenchFixture& f,const Section& s){
    if(!f.section.valid()||!s.valid()||s.width!=f.section.width||s.height!=f.section.height||s.specimen!=f.section.specimen)
        throw std::invalid_argument("trench specimen incompatible");
    TrenchMetrics d;
    for(int y=0;y<s.height;++y)for(int x=0;x<s.width;++x){
        auto a=f.section.at(x,y),b=s.at(x,y);
        if(a==Material::Mask&&b!=Material::Mask)++d.maskLost;
        if(b==Material::Film){
            ++d.retainedFilm;
            if(y>=f.surface){
                if((x>0&&s.at(x-1,y)==Material::Si)||(x+1<s.width&&s.at(x+1,y)==Material::Si))++d.sidewallFilm;
                if(y+1<s.height&&s.at(x,y+1)==Material::Si)++d.floorFilm;
            }
        }
        if(a==Material::Si&&b!=Material::Si)++d.siRemoved;
        if(b!=Material::Si&&b!=Material::Mask&&b!=Material::Film&&b!=Material::Empty)
            throw std::invalid_argument("not a Si/film section");
    }
    for(unsigned j=0;j<2;++j){
        const auto a=f.openings[j];
        const int lo=j?f.split:0, hi=j?s.width:f.split;
        auto& m=d.feature[j];
        for(int y=f.surface;y<s.height;++y){
            unsigned run=0,best=0,count=0;
            for(int x=lo;x<hi;++x){
                if(f.section.at(x,y)==Material::Si&&s.at(x,y)!=Material::Si){
                    ++m.removed; ++count; if(x<a.left||x>=a.right)++m.underMaskRemoved;
                    best=std::max(best,++run);
                }else run=0;
            }
            if(count)m.depth=unsigned(y-f.surface+1);
            m.maximumWidth=std::max(m.maximumWidth,best);
            m.widthByDepth.push_back(best);
        }
        m.widthByDepth.resize(m.depth);
        int previousSign=0;
        for(unsigned i=1;i<m.widthByDepth.size();++i){
            const int diff=int(m.widthByDepth[i])-int(m.widthByDepth[i-1]);
            const int sign=(diff>0)-(diff<0);
            if(sign&&previousSign&&sign!=previousSign)++m.edgeTurns;
            if(sign)previousSign=sign;
        }
    }
    return d;
}
}

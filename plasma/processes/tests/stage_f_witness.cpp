// SPDX-License-Identifier: GPL-3.0-only
#include "examples/nanogrowth_fixture.hpp"
#include <iostream>
#include <stdexcept>
#include <queue>
using namespace sift::plasma;
using namespace sift::plasma::processes;
using namespace sift::plasma::examples;
namespace {
unsigned checks=0;
void require(bool b,const char* label){if(!b)throw std::runtime_error(label);++checks;}
void connected(const NanoGrowth& n){
    // Verify every newly-grown cell has a path through cells of that owner's
    // film to the immediately adjacent anchored specimen, independently.
    auto w=n.section().width;
    for(std::size_t s=0;s<n.seeds().size();++s){
        auto seed=n.seeds()[s];
        std::queue<int> q;
        std::vector<bool> seen(n.owners().size());
        auto put=[&](int x,int y){
            if(!n.section().inside(x,y))return;
            auto p=y*w+x;
            if(!seen[p]&&n.owners()[p]==static_cast<int>(s)){seen[p]=true;q.push(p);}
        };
        put(seed.x,seed.y-1);
        unsigned found=0;
        while(!q.empty()){auto p=q.front();q.pop();++found;int x=p%w,y=p/w;
            put(x-1,y);put(x+1,y);put(x,y-1);put(x,y+1);}
        require(found==n.metrics()[s].occupied,"film connected to actual seed");
    }
}
}
int main(){
    try{
        auto f=patternedNanoFixture();
        NanoGrowth axial(f.section,f.seeds,120),fan(f.section,f.seeds,120);
        auto zero=axial.advance(0,NanoShape::Axial);
        require(zero.emitted==0&&axial.section()==f.section,"zero request no mutation");
        auto a=axial.advance(120,NanoShape::Axial),b=fan.advance(120,NanoShape::Fanned);
        require(a.emitted==120&&b.emitted==120,"matched finite emission");
        require(a.deposited==96&&b.deposited==96,"matched accepted stock");
        require(a.unused==24&&b.unused==24,"blocked seed stock unused");
        require(axial.balanced()&&fan.balanced(),"ledger and physical occupancy");
        const auto am=axial.metrics(),fm=fan.metrics();
        for(std::size_t i=0;i<4;++i){
            require(am[i].occupied==24&&am[i].height==24&&am[i].width==1,"axial site geometry");
            require(fm[i].occupied==24&&fm[i].height<24&&fm[i].width>1,"fanned site geometry");
        }
        require(am[4].occupied==0&&fm[4].occupied==0,"sealed cavity no growth");
        require(axial.section().count()[static_cast<unsigned>(Material::Film)]==96,"actual film occupancy");
        require(fan.section().count()[static_cast<unsigned>(Material::Film)]==96,"actual fanned occupancy");
        require(axial.section().at(27,26)==Material::Empty&&fan.section().at(27,26)==Material::Empty,"unseeded control between stripes");
        require(axial.advance(120,NanoShape::Axial).emitted==0&&axial.remaining()==0,"depleted stock no additional growth");
        NanoGrowth unseeded(f.section,{},30);
        auto u=unseeded.advance(100,NanoShape::Axial);
        require(u.emitted==30&&u.deposited==0&&u.unused==30&&unseeded.section()==f.section&&unseeded.balanced(),"unseeded no blanket growth");
        NanoGrowth low(f.section,f.seeds,7);
        auto l=low.advance(100,NanoShape::Axial);
        require(l.emitted==7&&l.deposited==6&&l.unused==1&&low.balanced(),"limited supply");
        NanoGrowth split(f.section,f.seeds,120);
        split.advance(13,NanoShape::Fanned);
        auto resumed=split;
        resumed.advance(107,NanoShape::Fanned);
        require(resumed.section()==fan.section()&&resumed.owners()==fan.owners()&&resumed.ledger()==fan.ledger()&&resumed.balanced(),"split/copy state deterministic");
        bool rejected=false;try{resumed.advance(4097,NanoShape::Axial);}catch(const std::invalid_argument&){rejected=true;}
        require(rejected&&resumed.section()==fan.section(),"invalid numerical step rejected unchanged");
        bool duplicate=false;try{NanoGrowth wrong(f.section,{{8,27},{8,27}},1);}catch(const std::invalid_argument&){duplicate=true;}
        require(duplicate,"duplicate seed rejected");
        connected(axial); connected(fan);
        // An existing cap stops the first axial extension; it is not painted over.
        auto cap=f;cap.section.cells[25*cap.section.width+8]=Material::Mask;
        NanoGrowth stopped(cap.section,{{8,27}},12);
        auto d=stopped.advance(12,NanoShape::Axial);
        require(d.deposited==1&&d.unused==11&&stopped.section().at(8,25)==Material::Mask&&stopped.balanced(),"cap halts axial growth");
        for(std::size_t i=0;i<4;++i)
            std::cout<<"site "<<i<<" axial "<<am[i].occupied<<"/"<<am[i].height<<"/"<<am[i].width
                     <<" fanned "<<fm[i].occupied<<"/"<<fm[i].height<<"/"<<fm[i].width<<" (cells/height/width)\n";
        std::cout<<"Stage F patterned growth witness PASS "<<checks<<" checks; 120 emitted, 96 accepted, 24 unused, all sealed/unseeded controls unchanged.\n";
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}

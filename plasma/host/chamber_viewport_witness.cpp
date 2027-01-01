// SPDX-License-Identifier: GPL-3.0-only
#include "app/chamber_viewport.hpp"
#include <iostream>
using namespace sift::plasma::app;
int main(){
    unsigned checks=0;
    auto require=[&](bool ok,const char* msg){
        ++checks;if(!ok){std::cerr<<msg<<"\n";std::exit(1);}
    };
    // Bottom coordinate of final row, relative to the virtual card origin:
    // these are independently calculated from the documented row layouts.
    const int finalRow[]={115,217,217,217,115,266,266,313,313,313,228,228,324,303,259,259};
    for(unsigned mode=0;mode<static_cast<unsigned>(Mode::Count);++mode){
        const int minimum=chamberContentHeight(static_cast<Mode>(mode),0,5);
        require(minimum>=finalRow[mode],"last row would be clipped even at scroll end");
        for(int height:{150,180,215,250,300,350,600}){
            auto v=chamberViewport(height,minimum,0);
            require(v.offset==0&&v.visibleHeight<=height,"bad initial viewport");
            require(v.contentHeight>=height-v.maxOffset&&v.contentHeight>=minimum,"content lost");
            require(v.move(-80)==0,"negative scroll not clamped");
            auto end=chamberViewport(height,minimum,100000);
            require(end.offset==end.maxOffset&&end.offset+end.visibleHeight==end.contentHeight,"last row unreachable");
            require(end.move(80)==end.offset,"end scroll not clamped");
            require(!v.scrollable()||v.visibleHeight+26==height,"footer not reserved");
            require(chamberViewport(1000,minimum,end.offset).offset==0,"resize stale offset");
        }
    }
    for(int span:{9,25,65}){
        auto minimum=chamberContentHeight(Mode::ReferenceEtch,span);
        require(minimum-130>=span,"field disk cannot fit");
        const int unit=std::max(1,std::min(226,minimum-300)/span);
        // Map then four diagnostic rows, equal-width projected graph and
        // six rows with up to three authored intervals.
        require(31+span*unit+6+94+32+4+120<=minimum,"field projection footer overflow");
    }
    for(int sites:{0,1,5,30}){
        auto minimum=chamberContentHeight(Mode::NanoCVD,0,sites);
        require(minimum>=39+22*(6+std::max(1,sites))+20,"nano rows lost");
    }
    std::cout<<checks<<" chamber viewport geometry assertions passed\n";
}

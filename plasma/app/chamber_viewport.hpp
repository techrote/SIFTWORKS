// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/session.hpp"
#include <algorithm>

namespace sift::plasma::app {
// Pixel-only presentation policy. No session mutation, no simulation units.
inline int chamberContentHeight(Mode mode, int fieldSpan=0, int nanoSites=0){
    if(fieldSpan>0) return 300+std::max(100,fieldSpan);
    if(beamMode(mode))return 270;
    if(mode==Mode::NanoCVD)return 40+22*(7+std::max(1,nanoSites));
    if(mode==Mode::ALD)return 350;
    if(depositionMode(mode))return 265;
    if(deepMode(mode))return 325;
    if(polishMode(mode))return 274;
    if(named(mode))return 225;
    return 120;
}
struct ChamberViewport {
    int visibleHeight,contentHeight,offset,maxOffset;
    bool scrollable() const {return maxOffset>0;}
    int move(int delta)const{return std::clamp(offset+delta,0,maxOffset);}
};
inline ChamberViewport chamberViewport(int available,int minimum,int requested){
    available=std::max(1,available);
    if(minimum<=available)return {available,available,0,0};
    const int visible=std::max(1,available-26);
    const int maxOffset=minimum-visible;
    return {visible,minimum,std::clamp(requested,0,maxOffset),maxOffset};
}
}

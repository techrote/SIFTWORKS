// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "model/lab.hpp"
#include "processes/chamber_field.hpp"
#include <algorithm>
namespace sift::plasma::app {
inline const char* fieldName(processes::FieldFamily f){
    switch(f){case processes::FieldFamily::BroadDome:return "Broad dome";
    case processes::FieldFamily::FlatPlate:return "Flat plate";
    case processes::FieldFamily::DiffuseCloud:return "Diffuse cloud";
    case processes::FieldFamily::DirectedSpot:return "Directed spot";}
    return "Invalid";
}
// Collapse the sampled disk onto the canonical section x axis. Distribute every
// angular integer weight exactly across matching columns; no site lookup per packet.
inline LaunchColumns projectField(const processes::Field& f,int width){
    if(width<=0)throw std::invalid_argument("invalid section width");
    const int span=2*static_cast<int>(f.spec.radius)+1;
    std::vector<std::array<std::uint64_t,3>> strips(span);
    for(const auto& site:f.sites)
        for(unsigned d=0;d<3;d++)strips[site.x+f.spec.radius][d]+=site.directions[d];
    LaunchColumns out(width);
    for(int i=0;i<span;i++){
        const int lo=i*width/span;
        const int hi=std::min(width,std::max(lo+1,(i+1)*width/span));
        for(unsigned d=0;d<3;d++)for(int x=lo;x<hi;x++)
            out[x][d]+=strips[i][d]/(hi-lo)+(static_cast<std::uint64_t>(x-lo)<strips[i][d]%(hi-lo));
    }
    return out;
}
}

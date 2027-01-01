// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/session.hpp"
#include <numeric>

namespace sift::plasma::app {
// Exact sums of the canonical model's projected input, not measured flux or
// inferred arrival counts. Gaps in authored regions remain visible.
struct FieldProjection {
    std::vector<std::array<std::uint64_t,3>> regions;
    std::array<std::uint64_t,3> unassigned{}, total{};
};
inline std::uint64_t weightSum(const std::array<std::uint64_t,3>& v){
    return v[0]+v[1]+v[2];
}
inline FieldProjection observeFieldProjection(const Session& s){
    FieldProjection out;
    if(!s.field())return out;
    out.regions.resize(s.regions().size());
    const auto& columns=s.fieldColumns();
    for(std::size_t x=0;x<columns.size();++x){
        auto* dest=&out.unassigned;
        for(std::size_t i=0;i<s.regions().size();++i){
            const auto& w=s.regions()[i];
            if(int(x)>=w.begin&&int(x)<w.end){dest=&out.regions[i];break;}
        }
        for(unsigned d=0;d<3;++d){(*dest)[d]+=columns[x][d];out.total[d]+=columns[x][d];}
    }
    return out;
}
inline std::string projectedWeights(const std::array<std::uint64_t,3>& v){
    return std::to_string(v[0])+"/"+std::to_string(v[1])+"/"+std::to_string(v[2]);
}
inline std::string fieldProjectionText(const Session& s){
    if(!s.field())return "Field off: no projected weights; uniform legacy launch.";
    const auto p=observeFieldProjection(s);
    std::ostringstream o;
    o<<"Projected launch weights L/N/R (model input, not arrival counts) "<<projectedWeights(p.total)<<"\n";
    for(std::size_t i=0;i<p.regions.size();++i){
        const auto w=s.regions()[i];
        o<<"Region ["<<w.begin<<","<<w.end<<") "<<projectedWeights(p.regions[i])<<"\n";
    }
    o<<"Unassigned columns "<<projectedWeights(p.unassigned)<<"\n";
    if(!weightSum(p.total))o<<"Dark field: no projected launch weight.\n";
    o<<"Actual accepted cells: removed "<<s.lab().ledger().acceptedEtch<<", film "<<s.lab().ledger().acceptedFilm;
    return o.str();
}
}

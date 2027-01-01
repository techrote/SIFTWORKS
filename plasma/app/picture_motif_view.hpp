// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../processes/picture_motif_search.hpp"
#include <sstream>

namespace sift::plasma::app {
// Deliberately explicit tile/search boxes, no implicit alignment or region edits.
// Page numbers are zero-based; the census always covers the entire finite search.
inline constexpr std::size_t motifPageSize=32;
inline std::optional<std::string> pictureMotifText(const Session& s,std::istream& in){
    processes::MotifBox t,r;int page=0;std::string extra;
    if(!(in>>t.left>>t.top>>t.right>>t.bottom>>r.left>>r.top>>r.right>>r.bottom))return std::nullopt;
    in>>std::ws;
    if(!in.eof()&&(!(in>>page)||(in>>extra)))return std::nullopt;
    if(page<0)return std::nullopt;
    auto result=processes::observePictureMotif(s,t,r);if(!result)return std::nullopt;
    const auto size=result->matches.size();
    const auto pages=std::max(std::size_t(1),(size+motifPageSize-1)/motifPageSize);
    if(std::size_t(page)>=pages)return std::nullopt;
    const auto begin=std::size_t(page)*motifPageSize,end=std::min(size,begin+motifPageSize);
    std::ostringstream out;
    out<<"Fictional exact palette motif | tile ["<<t.left<<','<<t.top<<','<<t.right<<','<<t.bottom
       <<") | search ["<<r.left<<','<<r.top<<','<<r.right<<','<<r.bottom<<")\n"
       <<"Committed entries: "<<result->committedEntries<<" | pending excluded: "<<(result->pendingSurface?"yes":"no")<<"\n"
       <<"Motif census: neither "<<result->counts[0]<<" | lost "<<result->counts[1]<<" | gained "<<result->counts[2]<<" | both "<<result->counts[3]<<"\n"
       <<"Motif matching origins: "<<size<<" | page "<<page<<" of "<<pages<<" (zero based) | shown ["<<begin<<','<<end<<")\n";
    constexpr const char* names[]={"neither","lost","gained","both"};
    for(std::size_t i=begin;i<end;++i){const auto& m=result->matches[i];out<<"Origin "<<m.x<<' '<<m.y<<' '<<names[unsigned(m.status)]<<'\n';}
    out<<"Read only. Half-open rectangles; overlapping origins allowed. No physical measurement.";
    return out.str();
}
inline constexpr const char* motifUsage="motif-search TL TT TR TB SL ST SR SB [PAGE] (half-open; page 0-based; valid bounds and work limit required)";
} // namespace sift::plasma::app

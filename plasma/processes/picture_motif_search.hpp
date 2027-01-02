// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../app/session.hpp"

namespace sift::plasma::processes {
// Search a finite fictional palette picture for an explicitly selected reference
// tile; exact colour equality only. Not process metrology, machine advice, or
// material identity tracking. All bounds are half-open drawing-cell coordinates.
struct MotifBox {
    int left=0,top=0,right=0,bottom=0;
    bool operator==(const MotifBox&) const=default;
};
enum class MotifStatus : unsigned { Neither, ReferenceOnly, CurrentOnly, Both };
struct MotifOrigin {
    int x=0,y=0;
    MotifStatus status=MotifStatus::Neither;
    bool operator==(const MotifOrigin&) const=default;
};
struct MotifSearch {
    MotifBox tile, search;
    std::vector<MotifOrigin> matches; // row-major; only union, overlapping allowed
    std::array<std::uint64_t,4> counts{}; // includes candidate origins matching neither
    std::size_t committedEntries=0;
    bool pendingSurface=false;
    bool operator==(const MotifSearch&) const=default;
};
inline std::optional<MotifSearch> searchPictureMotif(const Section& reference,
    const Section& current,MotifBox tile,MotifBox search) {
    if(!reference.valid()||!current.valid()||reference.width!=current.width||
       reference.height!=current.height||reference.specimen!=current.specimen)return std::nullopt;
    auto valid=[&](MotifBox b){return b.left>=0&&b.top>=0&&b.right>b.left&&
        b.bottom>b.top&&b.right<=reference.width&&b.bottom<=reference.height;};
    if(!valid(tile)||!valid(search))return std::nullopt;
    const int w=tile.right-tile.left,h=tile.bottom-tile.top;
    const int nx=search.right-search.left-w+1,ny=search.bottom-search.top-h+1;
    if(nx<=0||ny<=0)return std::nullopt;
    // Explicit worst-case work bound, never return a deceptively partial census.
    constexpr std::uint64_t comparisonBudget=16000000;
    const auto area=std::uint64_t(w)*h;
    const auto candidates=std::uint64_t(nx)*ny;
    if(candidates>comparisonBudget/(2*area))return std::nullopt;
    auto equal=[&](const Section& stage,int ox,int oy){
        for(int y=0;y<h;++y)for(int x=0;x<w;++x)
            if(stage.at(ox+x,oy+y)!=reference.at(tile.left+x,tile.top+y))return false;
        return true;
    };
    MotifSearch result{};result.tile=tile;result.search=search;
    for(int y=search.top;y<search.top+ny;++y)for(int x=search.left;x<search.left+nx;++x){
        const auto cls=MotifStatus(unsigned(equal(reference,x,y))+
                                  2u*unsigned(equal(current,x,y)));
        ++result.counts[unsigned(cls)];
        if(cls!=MotifStatus::Neither)result.matches.push_back({x,y,cls});
    }
    return result;
}
inline std::optional<MotifSearch> observePictureMotif(const app::Session& s,
    MotifBox tile,MotifBox search){
    auto r=searchPictureMotif(s.lab().reference(),s.lab().section(),tile,search);
    if(r){r->committedEntries=s.lab().history().size();r->pendingSurface=s.pendingSurface()!=nullptr;}
    return r;
}
} // namespace sift::plasma::processes


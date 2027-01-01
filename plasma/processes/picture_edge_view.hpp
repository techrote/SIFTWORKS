// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../app/session.hpp"
#include <cstdint>

namespace sift::plasma::processes {
// Exact orthogonal colour adjacencies in a fictional picture. Not a measure
// of physical interface area, transport access, thickness or process settings.
// Horizontal: left -> right; vertical: upper -> lower. Each internal edge is
// counted once, and belongs to the column of its first endpoint.
enum class PictureEdgeDirection : unsigned { Horizontal, Vertical, Count };
enum class PictureEdgeTransition : unsigned {
    SamePair, NewBoundary, LostBoundary, ChangedBoundary, ChangedUniform, Count
};
constexpr unsigned pictureEdgeDirections=unsigned(PictureEdgeDirection::Count);
constexpr unsigned pictureEdgeClasses=unsigned(PictureEdgeTransition::Count);
using ColourPairCensus=std::array<std::array<std::uint64_t,material_count>,material_count>;
struct PictureEdgeCensus {
    ColourPairCensus before{},after{};
    std::array<std::uint64_t,pictureEdgeClasses> transitions{};
    bool operator==(const PictureEdgeCensus&) const=default;
};
struct PictureEdgeRegion {
    FeatureWindow window;
    std::array<PictureEdgeCensus,pictureEdgeDirections> directions{};
};
struct PictureEdgeView {
    std::vector<PictureEdgeRegion> regions;
    std::size_t committedEntries=0;
    bool pendingSurface=false;
};
inline PictureEdgeTransition classifyPictureEdge(Material a,Material b,Material c,Material d){
    if(a==c&&b==d)return PictureEdgeTransition::SamePair;
    if(a==b)return c==d?PictureEdgeTransition::ChangedUniform:PictureEdgeTransition::NewBoundary;
    return c==d?PictureEdgeTransition::LostBoundary:PictureEdgeTransition::ChangedBoundary;
}
// Regions select anchor columns, not independent clipped pictures: horizontal
// edges reaching the next column remain counted even at the region's right
// edge. Outside-picture edges are never invented. Ordered nonoverlap prevents
// double attribution; adjacent regions partition the full picture exactly.
inline std::optional<PictureEdgeView> pictureEdges(const Section& ref,const Section& current,
    std::span<const FeatureWindow> windows) {
    if(!ref.valid()||!current.valid()||ref.width!=current.width||
       ref.height!=current.height||ref.specimen!=current.specimen||
       windows.empty()||windows.size()>3)return std::nullopt;
    int end=0;for(auto w:windows){
        if(w.begin<end||w.end<=w.begin||w.end>ref.width)return std::nullopt;
        end=w.end;
    }
    PictureEdgeView out;
    for(auto w:windows){
        PictureEdgeRegion row{};row.window=w;
        for(int y=0;y<ref.height;++y)for(int x=w.begin;x<w.end;++x){
            for(unsigned dir=0;dir<pictureEdgeDirections;++dir){
                const int nx=x+(dir==0),ny=y+(dir==1);
                if(!ref.inside(nx,ny))continue;
                const auto a=ref.at(x,y),b=ref.at(nx,ny),c=current.at(x,y),d=current.at(nx,ny);
                auto& edge=row.directions[dir];
                ++edge.before[unsigned(a)][unsigned(b)];
                ++edge.after[unsigned(c)][unsigned(d)];
                ++edge.transitions[unsigned(classifyPictureEdge(a,b,c,d))];
            }
        }
        out.regions.push_back(row);
    }
    return out;
}
inline std::optional<PictureEdgeView> observePictureEdges(const app::Session& s,
    std::span<const FeatureWindow> windows){
    auto r=pictureEdges(s.lab().reference(),s.lab().section(),windows);
    if(r){r->committedEntries=s.lab().history().size();r->pendingSurface=s.pendingSurface()!=nullptr;}
    return r;
}
} // namespace sift::plasma::processes

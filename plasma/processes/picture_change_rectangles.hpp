// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../app/session.hpp"
#include <cstdint>

namespace sift::plasma::processes {
// Exact change rectangles in a fictional palette picture. Intended as a
// compact highlight overlay, not a physical measurement or activity history.
// Half-open cell coordinates. A rectangle has one ordered colour-change pair;
// unchanged coordinates never occur. Consecutive rows with identical run
// extents/pairs merge vertically. This is not a minimum rectangle cover.
struct PictureChangeRect {
    int left=0,top=0,right=0,bottom=0;
    Material before=Material::Empty,after=Material::Empty;
    bool operator==(const PictureChangeRect&) const=default;
};
struct PictureChangeBand {
    FeatureWindow window;
    std::uint64_t changed=0;
    std::array<Counts,material_count> pairs{};
    std::vector<PictureChangeRect> rectangles;
};
struct PictureChangeView {
    int width=0,height=0;
    std::vector<PictureChangeBand> regions;
    std::size_t committedEntries=0;
    bool pendingSurface=false;
};
// Selected windows clip at their own bounds. Counts partition exactly across
// adjoining windows, but rectangle IDs/extents are local to each window.
// No inference about the intermediate state, severity, geometry in physical
// units, process behaviour, or material persistence.
inline std::optional<PictureChangeView> pictureChangeRectangles(
    const Section& ref,const Section& now,std::span<const FeatureWindow> windows){
    if(!ref.valid()||!now.valid()||ref.width!=now.width||ref.height!=now.height||
       ref.specimen!=now.specimen||windows.empty()||windows.size()>3)return std::nullopt;
    int end=0;
    for(auto w:windows){if(w.begin<end||w.end<=w.begin||w.end>ref.width)return std::nullopt;end=w.end;}
    PictureChangeView out{};out.width=ref.width;out.height=ref.height;
    for(auto w:windows){
        PictureChangeBand band{};band.window=w;
        std::vector<std::size_t> prev,active;
        for(int y=0;y<ref.height;++y){
            active.clear();std::size_t p=0;
            for(int x=w.begin;x<w.end;){
                const auto a=ref.at(x,y),b=now.at(x,y);
                if(a==b){++x;continue;}
                const int left=x++;
                while(x<w.end&&ref.at(x,y)==a&&now.at(x,y)==b)++x;
                const auto n=std::uint64_t(x-left);
                band.changed+=n;band.pairs[unsigned(a)][unsigned(b)]+=n;
                while(p<prev.size()&&band.rectangles[prev[p]].left<left)++p;
                if(p<prev.size()){
                    const auto idx=prev[p];auto& r=band.rectangles[idx];
                    if(r.left==left&&r.right==x&&r.before==a&&r.after==b){
                        r.bottom=y+1;active.push_back(idx);continue;
                    }
                }
                active.push_back(band.rectangles.size());
                band.rectangles.push_back({left,y,x,y+1,a,b});
            }
            prev.swap(active);
        }
        out.regions.push_back(std::move(band));
    }
    return out;
}
inline std::optional<PictureChangeView> observePictureChanges(const app::Session& s,
    std::span<const FeatureWindow> windows){
    auto r=pictureChangeRectangles(s.lab().reference(),s.lab().section(),windows);
    if(r){r->committedEntries=s.lab().history().size();r->pendingSurface=s.pendingSurface()!=nullptr;}
    return r;
}
} // namespace sift::plasma::processes
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <algorithm>
#include <optional>
#include <span>
#include <cstdlib>

namespace sift::plasma::examples {
// Fresh fictional colour-picture authoring only. No process laws, dimensions,
// recipes, operating settings or equipment interpretation. Never edit live Lab state.
enum class StencilShape : unsigned { Rectangle, Ellipse, Diamond };
struct PictureStroke {
    int x=0,y=0,width=1,height=1; // half-open integer drawing bounds
    StencilShape shape=StencilShape::Rectangle;
    Material paint=Material::Empty;
    std::optional<Material> match; // absent = any; otherwise current draft colour
    bool mirror=false; // reflect horizontally in entire picture; union per stroke
};
struct StrokeCensus { std::size_t footprint=0,matched=0,changed=0; };
struct FreshPicturePreview {
    Section picture;
    std::vector<StrokeCensus> strokes;
    std::size_t changedCoordinates=0;
    Counts before{},after{};
};
inline constexpr std::size_t maxPictureStrokes=64;
inline bool validPictureStroke(const Section& s,const PictureStroke& r){
    return r.x>=0&&r.y>=0&&r.width>0&&r.height>0&&r.x<s.width&&r.y<s.height&&
        r.width<=s.width-r.x&&r.height<=s.height-r.y&&
        unsigned(r.shape)<=unsigned(StencilShape::Diamond)&&unsigned(r.paint)<material_count&&
        (!r.match||unsigned(*r.match)<material_count);
}
inline bool stencilCell(const PictureStroke& r,int x,int y){
    const int localX=x-r.x,localY=y-r.y;
    if(localX<0||localY<0||localX>=r.width||localY>=r.height)return false;
    const auto dx=std::int64_t(2*localX+1-r.width),dy=std::int64_t(2*localY+1-r.height);
    const auto w=std::int64_t(r.width),h=std::int64_t(r.height);
    if(r.shape==StencilShape::Rectangle)return true;
    if(r.shape==StencilShape::Diamond)return std::abs(dx)*h+std::abs(dy)*w<=w*h;
    return dx*dx*h*h+dy*dy*w*w<=w*w*h*h;
}
// All strokes validated before any output is constructed. Strokes are explicitly
// ordered; match filters see the draft from preceding strokes, and final net
// changes are distinct from cumulative changed writes. Mirror overlap is a union.
// Severity planes are refused rather than silently deleted or misregistered.
inline std::optional<FreshPicturePreview> previewFreshPicture(const Section& source,
        std::span<const PictureStroke> strokes){
    if(!source.valid()||!source.damage.empty()||strokes.size()>maxPictureStrokes)return std::nullopt;
    for(const auto& r:strokes)if(!validPictureStroke(source,r))return std::nullopt;
    FreshPicturePreview out;out.picture=source;out.before=source.count();out.strokes.reserve(strokes.size());
    for(const auto& r:strokes){
        StrokeCensus c;
        for(int y=r.y;y<r.y+r.height;++y)for(int x=0;x<source.width;++x){
            if(!stencilCell(r,x,y)&&(!r.mirror||!stencilCell(r,source.width-1-x,y)))continue;
            ++c.footprint;auto& m=out.picture.cells[std::size_t(y)*source.width+x];
            if(r.match&&m!=*r.match)continue;
            ++c.matched;if(m!=r.paint){m=r.paint;++c.changed;}
        }
        out.strokes.push_back(c);
    }
    for(std::size_t i=0;i<source.cells.size();++i)out.changedCoordinates+=out.picture.cells[i]!=source.cells[i];
    out.after=out.picture.count();return out;
}
// A UI can compare exact source bytes at acceptance, then re-run the preview.
// It still MUST enforce explicit fresh-sample confirmation and protect live history.
inline std::optional<FreshPicturePreview> acceptFreshPicture(const Section& expected,
        const Section& actual,std::span<const PictureStroke> strokes){
    if(expected!=actual)return std::nullopt;
    return previewFreshPicture(actual,strokes);
}
} // namespace sift::plasma::examples

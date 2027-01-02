// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "fresh_picture_motif.hpp"

namespace sift::plasma::examples {
// A reversible, dimensionless palette-picture wrapping translation. Pixels
// stay inside the selected rectangle; no model or physical interpretation.
struct PictureWrap {
    PictureRect rect;
    int dx=0,dy=0;
    bool operator==(const PictureWrap& rhs)const{
        return rect.x==rhs.rect.x&&rect.y==rhs.rect.y&&
            rect.width==rhs.rect.width&&rect.height==rhs.rect.height&&
            dx==rhs.dx&&dy==rhs.dy;
    }
};
struct PictureWrapPreview {
    Section picture;
    PictureWrap operation;
    Counts histogram{};
    int wrappedX=0,wrappedY=0;
    std::size_t selected=0,changed=0;
};
// Normalize separately before adding to a bounded pixel coordinate. Even
// extreme signed requests cannot overflow or expand picture dimensions.
inline int pictureWrapOffset(int distance,int extent){
    const int remainder=distance%extent;
    return remainder<0?remainder+extent:remainder;
}
inline std::optional<PictureWrapPreview> previewFreshPictureWrap(
        const Section& source,const PictureWrap& operation){
    if(!source.valid()||!source.damage.empty()||!validMotifRect(source,operation.rect))return {};
    const auto r=operation.rect;
    PictureWrapPreview out{source,operation,source.count()};
    out.wrappedX=pictureWrapOffset(operation.dx,r.width);
    out.wrappedY=pictureWrapOffset(operation.dy,r.height);
    for(int y=0;y<r.height;++y)for(int x=0;x<r.width;++x){
        const int xx=(x+out.wrappedX)%r.width,yy=(y+out.wrappedY)%r.height;
        const auto value=source.at(r.x+x,r.y+y);
        const auto destination=std::size_t(r.y+yy)*source.width+r.x+xx;
        ++out.selected;
        if(value!=source.cells[destination])++out.changed;
        out.picture.cells[destination]=value;
    }
    return out;
}
inline std::optional<PictureWrapPreview> acceptFreshPictureWrap(
        const Section& expected,const Section& current,const PictureWrapPreview& reviewed,
        const PictureWrap& submitted){
    if(expected!=current||reviewed.operation!=submitted)return {};
    auto exact=previewFreshPictureWrap(current,submitted);
    if(!exact||exact->picture!=reviewed.picture||exact->histogram!=reviewed.histogram||
       exact->wrappedX!=reviewed.wrappedX||exact->wrappedY!=reviewed.wrappedY||
       exact->selected!=reviewed.selected||exact->changed!=reviewed.changed)return {};
    return exact;
}
} // namespace sift::plasma::examples

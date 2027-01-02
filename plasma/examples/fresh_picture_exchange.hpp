// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "fresh_picture_motif.hpp"

namespace sift::plasma::examples {
// Equal-size disjoint rectangular picture patches exchange existing pixels.
// This is solely a fictional 2D palette-image operation, not a process edit.
struct PictureExchange {
    PictureRect a,b;
    bool operator==(const PictureExchange& rhs)const{
        auto eq=[](PictureRect p,PictureRect q){return p.x==q.x&&p.y==q.y&&p.width==q.width&&p.height==q.height;};
        return eq(a,rhs.a)&&eq(b,rhs.b);
    }
};
struct PictureExchangePreview {
    Section picture;
    PictureExchange exchange;
    Counts histogram{};
    std::size_t pairs=0,changed=0; // count pairs and changed individual pixels
};
inline std::optional<PictureExchangePreview> previewFreshPictureExchange(
        const Section& source,const PictureExchange& op){
    if(!source.valid()||!source.damage.empty()||!validMotifRect(source,op.a)||
       !validMotifRect(source,op.b)||op.a.width!=op.b.width||op.a.height!=op.b.height)return {};
    const auto a=op.a,b=op.b;
    // Bounds have been proved above; all sums are within picture dimensions.
    if(a.x<b.x+b.width&&b.x<a.x+a.width&&a.y<b.y+b.height&&b.y<a.y+a.height)return {};
    PictureExchangePreview out{source,op,source.count()};
    for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x){
        const auto ai=std::size_t(a.y+y)*source.width+a.x+x;
        const auto bi=std::size_t(b.y+y)*source.width+b.x+x;
        out.picture.cells[ai]=source.cells[bi];
        out.picture.cells[bi]=source.cells[ai];
        ++out.pairs;
        if(source.cells[ai]!=source.cells[bi])out.changed+=2;
    }
    return out;
}
inline std::optional<PictureExchangePreview> acceptFreshPictureExchange(
        const Section& expected,const Section& actual,const PictureExchangePreview& reviewed,
        const PictureExchange& submitted){
    if(expected!=actual||reviewed.exchange!=submitted)return {};
    auto p=previewFreshPictureExchange(actual,submitted);
    if(!p||p->picture!=reviewed.picture||p->histogram!=reviewed.histogram||
       p->pairs!=reviewed.pairs||p->changed!=reviewed.changed)return {};
    return p;
}
} // namespace sift::plasma::examples

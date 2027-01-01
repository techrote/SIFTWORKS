// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "fresh_picture_motif.hpp"

namespace sift::plasma::examples {
// Palette bucket for fresh 2D fictional drawings ONLY. Orthogonal colour
// adjacency is a drawing operation, not a physical access/transport model.
struct BucketFill {
    PictureRect bounds;
    int seedX=0, seedY=0;
    Material paint=Material::Empty;
    // By default refuse a component touching the selected rectangle perimeter.
    // A user may deliberately permit it (e.g. to paint a full background).
    bool enclosedOnly=true;
};
enum class BucketStatus { Invalid, Boundary, NoChange, Changed };
struct BucketPreview {
    BucketStatus status=BucketStatus::Invalid;
    Section picture;
    std::vector<std::size_t> selected; // deterministic traversal order
    Material original=Material::Empty;
};
inline BucketPreview previewFreshBucket(const Section& source,const BucketFill& op){
    if(!source.valid()||!source.damage.empty()||
       !validMotifRect(source,op.bounds)||unsigned(op.paint)>=material_count||
       op.seedX<op.bounds.x||op.seedY<op.bounds.y||
       op.seedX>=op.bounds.x+op.bounds.width||op.seedY>=op.bounds.y+op.bounds.height)
        return {};
    BucketPreview out; out.picture=source;
    out.original=source.at(op.seedX,op.seedY);
    const auto& r=op.bounds;
    auto index=[&](int x,int y){return std::size_t(y)*source.width+x;};
    std::vector<bool> visited(source.cells.size());
    out.selected.push_back(index(op.seedX,op.seedY));visited[out.selected.front()]=true;
    bool border=false;
    for(std::size_t i=0;i<out.selected.size();++i){
        const auto k=out.selected[i];
        const int x=int(k%source.width),y=int(k/source.width);
        border|=x==r.x||y==r.y||x==r.x+r.width-1||y==r.y+r.height-1;
        constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
        for(int d=0;d<4;++d){
            const int xx=x+dx[d],yy=y+dy[d];
            if(xx<r.x||xx>=r.x+r.width||yy<r.y||yy>=r.y+r.height)continue;
            const auto n=index(xx,yy);
            if(visited[n]||source.cells[n]!=out.original)continue;
            visited[n]=true;out.selected.push_back(n);
        }
    }
    if(op.enclosedOnly&&border){out.status=BucketStatus::Boundary;return out;}
    if(op.paint==out.original){out.status=BucketStatus::NoChange;return out;}
    for(auto k:out.selected)out.picture.cells[k]=op.paint;
    out.status=BucketStatus::Changed;
    return out;
}
// Explicit acceptance must recompute against an unchanged entire source.
// The caller separately guards actual session age, pending activity/program
// and explicit fresh-reference confirmation; this helper cannot change it.
inline std::optional<Section> acceptFreshBucket(const Section& expected,const Section& actual,
                                                const BucketFill& fill){
    if(expected!=actual)return std::nullopt;
    auto p=previewFreshBucket(actual,fill);
    if(p.status!=BucketStatus::Changed)return std::nullopt;
    return std::move(p.picture);
}
} // namespace sift::plasma::examples

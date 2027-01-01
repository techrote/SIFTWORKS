// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <optional>

namespace sift::plasma::examples {
// Fictional colour-picture clipboard. Only transforms integer picture motifs;
// no process geometry interpretation, material transfer, or live Session edit.
struct PictureRect { int x=0,y=0,width=1,height=1; };
enum class MotifTurn : unsigned { None, Clockwise90, Half, Clockwise270 };
enum class MotifPaste : unsigned { ReplaceAll, SkipEmptySource, EmptyDestinationOnly };
struct MotifPlacement {
    PictureRect source;
    int x=0,y=0;
    MotifTurn turn=MotifTurn::None;
    bool mirror=false; // reflect motif horizontally BEFORE rotating
    MotifPaste paste=MotifPaste::ReplaceAll;
};
struct MotifPreview {
    Section picture;
    int width=0,height=0; // transformed footprint
    std::size_t considered=0,skipped=0,unchanged=0,changed=0;
};
inline bool validMotifRect(const Section& s, PictureRect r) {
    return r.x>=0&&r.y>=0&&r.width>0&&r.height>0&&r.x<s.width&&r.y<s.height&&
        r.width<=s.width-r.x&&r.height<=s.height-r.y;
}
inline std::optional<MotifPreview> previewFreshMotif(const Section& source,const MotifPlacement& p) {
    if(!source.valid()||!source.damage.empty()||!validMotifRect(source,p.source)||
       unsigned(p.turn)>unsigned(MotifTurn::Clockwise270)||
       unsigned(p.paste)>unsigned(MotifPaste::EmptyDestinationOnly)) return std::nullopt;
    const auto r=p.source;
    const bool swap=p.turn==MotifTurn::Clockwise90||p.turn==MotifTurn::Clockwise270;
    const int width=swap?r.height:r.width,height=swap?r.width:r.height;
    if(!validMotifRect(source,{p.x,p.y,width,height}))return std::nullopt;
    MotifPreview out{source,width,height};
    for(int v=0;v<r.height;++v)for(int u=0;u<r.width;++u){
        const int mx=p.mirror?r.width-1-u:u;
        int x=mx,y=v;
        switch(p.turn){
            case MotifTurn::None: break;
            case MotifTurn::Clockwise90: x=r.height-1-v;y=mx;break;
            case MotifTurn::Half: x=r.width-1-mx;y=r.height-1-v;break;
            case MotifTurn::Clockwise270: x=v;y=r.width-1-mx;break;
        }
        // Both colours read from immutable input, even if source and destination
        // overlap. Every coordinate in the transformed rectangle is hit once.
        const auto colour=source.at(r.x+u,r.y+v);
        auto& dest=out.picture.cells[std::size_t(p.y+y)*source.width+p.x+x];
        ++out.considered;
        if((p.paste==MotifPaste::SkipEmptySource&&colour==Material::Empty)||
           (p.paste==MotifPaste::EmptyDestinationOnly&&dest!=Material::Empty)){
            ++out.skipped;continue;
        }
        if(dest==colour){++out.unchanged;continue;}
        dest=colour;++out.changed;
    }
    return out;
}
// Recompute from the same entire source at explicit fresh-sample acceptance;
// the app must separately protect pending/live history and request confirmation.
inline std::optional<MotifPreview> acceptFreshMotif(const Section& expected,const Section& actual,
        const MotifPlacement& p){
    if(expected!=actual)return std::nullopt;
    return previewFreshMotif(actual,p);
}
} // namespace sift::plasma::examples

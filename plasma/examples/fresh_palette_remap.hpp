// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "fresh_picture_motif.hpp"

namespace sift::plasma::examples {
// Dimensionless colour-picture recolouring only. Empty stays Empty and each
// occupied pixel stays occupied. Maps read the immutable original pixel once;
// swaps and cycles never cascade through intermediate colours.
struct PaletteRemap {
    PictureRect rect;
    std::array<Material,material_count> colours{
        Material::Empty,Material::InP,Material::Mask,Material::Film,
        Material::SiC,Material::GaN,Material::AlGaN,Material::Si};
    bool operator==(const PaletteRemap& p)const{
        return rect.x==p.rect.x&&rect.y==p.rect.y&&rect.width==p.rect.width&&
               rect.height==p.rect.height&&colours==p.colours;
    }
};
using PaletteTransitionCounts=std::array<Counts,material_count>;
struct PaletteRemapPreview {
    Section picture;
    PaletteRemap mapping;
    Counts before{},after{};
    PaletteTransitionCounts transitions{}; // selected source colour -> output colour
    std::uint64_t selected=0,changed=0;
};
inline std::optional<PaletteRemapPreview> previewFreshPaletteRemap(
        const Section& source,const PaletteRemap& mapping){
    if(!source.valid()||!source.damage.empty()||!validMotifRect(source,mapping.rect)||
        mapping.colours[0]!=Material::Empty)return {};
    for(unsigned i=1;i<material_count;++i)
        if(mapping.colours[i]==Material::Empty||unsigned(mapping.colours[i])>=material_count)return {};
    PaletteRemapPreview out{source,mapping};
    out.before=source.count();
    const auto r=mapping.rect;
    for(int y=r.y;y<r.y+r.height;++y)for(int x=r.x;x<r.x+r.width;++x){
        const auto original=source.at(x,y);
        const auto colour=mapping.colours[unsigned(original)];
        ++out.transitions[unsigned(original)][unsigned(colour)];
        ++out.selected;
        if(original!=colour)++out.changed;
        out.picture.cells[std::size_t(y)*source.width+x]=colour;
    }
    out.after=out.picture.count();
    return out;
}
// The review binds the entire original picture, exact selected rectangle and
// mapping. A caller must still protect fresh-reference confirmation/history.
inline std::optional<PaletteRemapPreview> acceptFreshPaletteRemap(
        const Section& expected,const Section& actual,const PaletteRemapPreview& reviewed,
        const PaletteRemap& submitted){
    if(expected!=actual||reviewed.mapping!=submitted)return {};
    auto p=previewFreshPaletteRemap(actual,submitted);
    if(!p||p->picture!=reviewed.picture||p->transitions!=reviewed.transitions||
       p->before!=reviewed.before||p->after!=reviewed.after||
       p->selected!=reviewed.selected||p->changed!=reviewed.changed)return {};
    return p;
}
} // namespace sift::plasma::examples

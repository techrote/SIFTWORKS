// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "fresh_picture_stencil.hpp"
#include <cstdint>

namespace sift::plasma::examples {
// Read-only fictional picture drawing history. This describes palette edits,
// not material transport, severity, manufacturing or physical process history.
struct PictureEditCell {
    std::uint8_t footprints=0, matched=0, changed=0;
    // One-based ordered stroke label. Zero means never changed, not colour 0.
    std::uint8_t lastChange=0;
    Material original=Material::Empty, final=Material::Empty;
    bool restored() const { return changed!=0 && original==final; }
};
struct PictureEditObservation {
    Section picture;
    std::vector<PictureEditCell> cells;
    std::vector<StrokeCensus> strokes;
    std::size_t neverCovered=0, coveredNoChange=0, restored=0, netChanged=0;
    std::size_t overwritten=0; // at least two actual colour changes
};
// Validation and bounds are inherited from the existing drawing helper.
// The observer cannot commit, edit saved state, or reinterpret a colour.
inline std::optional<PictureEditObservation> observePictureEdits(
        const Section& source, std::span<const PictureStroke> strokes){
    if(!source.valid()||!source.damage.empty()||strokes.size()>maxPictureStrokes)return std::nullopt;
    for(const auto& r:strokes)if(!validPictureStroke(source,r))return std::nullopt;
    static_assert(maxPictureStrokes<=255);
    PictureEditObservation out;
    out.picture=source;
    out.cells.resize(source.cells.size());
    out.strokes.reserve(strokes.size());
    for(std::size_t i=0;i<source.cells.size();++i)
        out.cells[i].original=out.cells[i].final=source.cells[i];
    for(std::size_t n=0;n<strokes.size();++n){
        const auto& r=strokes[n];
        StrokeCensus c;
        for(int y=r.y;y<r.y+r.height;++y)for(int x=0;x<source.width;++x){
            if(!stencilCell(r,x,y)&&(!r.mirror||!stencilCell(r,source.width-1-x,y)))continue;
            auto i=std::size_t(y)*source.width+x;
            auto& e=out.cells[i];
            ++e.footprints; ++c.footprint;
            if(r.match&&e.final!=*r.match)continue;
            ++e.matched; ++c.matched;
            if(e.final==r.paint)continue;
            ++e.changed; ++c.changed;
            e.final=r.paint;
            e.lastChange=static_cast<std::uint8_t>(n+1);
            out.picture.cells[i]=r.paint;
        }
        out.strokes.push_back(c);
    }
    for(const auto& e:out.cells){
        if(!e.footprints)++out.neverCovered;
        else if(!e.changed)++out.coveredNoChange;
        else if(e.restored())++out.restored;
        else ++out.netChanged;
        if(e.changed>=2)++out.overwritten;
    }
    return out;
}
} // namespace sift::plasma::examples

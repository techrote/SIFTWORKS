// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <algorithm>
#include <optional>

namespace sift::plasma::examples {
// New canvas bounds in *old* picture coordinates; negative origins add
// transparent rows/columns on that side. No scaling, interpolation or process
// interpretation. Positive offsets can crop pixels; the preview reports loss.
struct CanvasFrame {
    int x=0,y=0,width=1,height=1;
    bool operator==(const CanvasFrame&) const=default;
};
struct CanvasPreview {
    Section picture;
    CanvasFrame frame;
    Counts retained{},discarded{};
    std::uint64_t emptyPadding=0,occupiedDiscarded=0;
};
enum class CanvasCropPolicy { PreserveOccupied, AllowReviewedOccupiedCrop };

inline std::optional<CanvasPreview> previewFreshCanvas(const Section& source,CanvasFrame f){
    // Refuse severity instead of silently discarding it, including all-zero
    // planes. Bound dimensions and check for overlap without overflow.
    if(!source.valid()||!source.damage.empty()||
       f.width<1||f.width>512||f.height<1||f.height>512||
       f.x>=source.width||f.y>=source.height||
       f.x<=-f.width||f.y<=-f.height)return std::nullopt;
    const auto loX=std::max(0,f.x),loY=std::max(0,f.y);
    const auto hiX=std::min(source.width,f.x+f.width),hiY=std::min(source.height,f.y+f.height);
    CanvasPreview out{Section{f.width,f.height,source.specimen,
        std::vector<Material>(std::size_t(f.width)*f.height,Material::Empty)},f};
    out.emptyPadding=std::uint64_t(f.width)*f.height-std::uint64_t(hiX-loX)*(hiY-loY);
    for(int y=0;y<source.height;++y)for(int x=0;x<source.width;++x){
        const auto colour=source.at(x,y);
        const auto i=static_cast<unsigned>(colour);
        if(x>=loX&&x<hiX&&y>=loY&&y<hiY){
            out.picture.cells[std::size_t(y-f.y)*f.width+(x-f.x)]=colour;
            ++out.retained[i];
        }else{
            ++out.discarded[i];
            if(colour!=Material::Empty)++out.occupiedDiscarded;
        }
    }
    return out;
}
// Repeat exact preview at acceptance. This is for independent fresh reference
// authoring only. The UI still owns live-work/pending/sequence refusal and
// confirmation; there is no material event or persisted operation here.
inline std::optional<CanvasPreview> acceptFreshCanvas(const Section& reviewed,
    const Section& actual,CanvasFrame f,CanvasCropPolicy policy=CanvasCropPolicy::PreserveOccupied){
    if(reviewed!=actual||(policy!=CanvasCropPolicy::PreserveOccupied&&
       policy!=CanvasCropPolicy::AllowReviewedOccupiedCrop))return std::nullopt;
    auto p=previewFreshCanvas(actual,f);
    if(p&&p->occupiedDiscarded&&policy==CanvasCropPolicy::PreserveOccupied)return std::nullopt;
    return p;
}
} // namespace sift::plasma::examples

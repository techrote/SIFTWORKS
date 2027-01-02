// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include "../processes/workflow_readout.hpp"
#include <stdexcept>
#include <optional>

namespace sift::plasma::examples {
// A fictional material-colour cutaway for the virtual workflow tutorial.
// All lengths are integer drawing cells, NOT actual layer thicknesses or
// process recommendations. Existing materials are used solely as toy labels.
struct GalleryBay {
    unsigned halfWidth=5;
    unsigned shallow=3;
    unsigned extra=3;
    bool open=true;
    bool operator==(const GalleryBay&) const=default;
};
struct GalleryDrawing {
    GalleryBay left{}, right{7,4,4,true};
    bool operator==(const GalleryDrawing&) const=default;
};
inline bool validGalleryBay(const GalleryBay& v) {
    return v.halfWidth>=3&&v.halfWidth<=9&&v.shallow>=2&&v.shallow<=5&&v.extra>=2&&v.extra<=5;
}
namespace gallery_detail {
constexpr int width=72,height=44,top=12,leftCentre=18,rightCentre=54;
}
// Build a fresh, editable reference; the only state is authored geometry.
// The cap is separate from the stepped pocket. The enclosed witness is
// fixed, distinct, and not a physical process or a quality metric.
inline Section layerGallery(const GalleryDrawing& drawing={}) {
    if(!validGalleryBay(drawing.left)||!validGalleryBay(drawing.right))
        throw std::invalid_argument("gallery drawing outside toy bounds");
    constexpr int w=gallery_detail::width,h=gallery_detail::height,top=gallery_detail::top;
    Section s{w,h,"Virtual layer gallery (drawing cells)",std::vector<Material>(w*h,Material::Empty)};
    auto set=[&](int x,int y,Material m){s.cells[std::size_t(y)*w+x]=m;};
    for(int y=top;y<h;++y) for(int x=0;x<w;++x)
        set(x,y,y<top+5?Material::AlGaN:Material::GaN);
    for(int x=0;x<w;++x)set(x,top-1,Material::Mask);
    auto bay=[&](int centre,const GalleryBay& b){
        const int hw=int(b.halfWidth),lo=centre-hw,hi=centre+hw;
        for(int x=lo;x<hi;++x){
            if(b.open)set(x,top-1,Material::Empty);
            const int depth=int(b.shallow)+(x>=centre?int(b.extra):0);
            for(int y=top;y<top+depth;++y)set(x,y,Material::Empty);
        }
    };
    bay(gallery_detail::leftCentre,drawing.left); bay(gallery_detail::rightCentre,drawing.right);
    for(int x=32;x<40;++x)for(int y=31;y<35;++y)set(x,y,Material::Empty);
    return s;
}
// Recover only a geometry-exact authored drawing from an immutable reference,
// including saved/reopened edits. A title is neither proof nor a required tag.
// Recover the row fields from the two cutaways, then compare every cell against
// a regenerated canonical reference. A partial cap, extra notch, changed layer,
// or severity plane is not a supported gallery and must remain unclassified.
inline std::optional<GalleryDrawing> recognizeGallery(const Section& s){
    using namespace gallery_detail;
    if(s.width!=width||s.height!=height||!s.valid()||!s.damage.empty())return std::nullopt;
    auto read=[&](int centre)->std::optional<GalleryBay>{
        int lo=centre,hi=centre;
        while(lo>0&&s.at(lo-1,top)==Material::Empty)--lo;
        while(hi<width&&s.at(hi,top)==Material::Empty)++hi;
        if(centre-lo!=hi-centre)return std::nullopt;
        auto depth=[&](int x){int y=top;while(y<height&&s.at(x,y)==Material::Empty)++y;return y-top;};
        const int shallow=depth(centre-1),deep=depth(centre);
        if(deep<shallow)return std::nullopt;
        GalleryBay result{unsigned(centre-lo),unsigned(shallow),unsigned(deep-shallow),
                          s.at(centre,top-1)==Material::Empty};
        if(!validGalleryBay(result))return std::nullopt;
        return result;
    };
    auto left=read(leftCentre),right=read(rightCentre);
    if(!left||!right)return std::nullopt;
    GalleryDrawing drawing{*left,*right};
    if(layerGallery(drawing).cells!=s.cells)return std::nullopt;
    return drawing;
}
inline std::vector<processes::FeatureWindow> galleryWindows(){
    return {{0,27},{27,45},{45,72}};
}
} // namespace sift::plasma::examples

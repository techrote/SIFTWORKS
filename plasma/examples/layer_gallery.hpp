// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include "../processes/workflow_readout.hpp"
#include <stdexcept>

namespace sift::plasma::examples {
// A fictional material-colour cutaway for the virtual workflow tutorial.
// All lengths are integer drawing cells, NOT actual layer thicknesses or
// process recommendations. Existing materials are used solely as toy labels.
struct GalleryBay {
    unsigned halfWidth=5;
    unsigned shallow=3;
    unsigned extra=3;
    bool open=true;
};
struct GalleryDrawing {
    GalleryBay left{}, right{7,4,4,true};
};
inline bool validGalleryBay(const GalleryBay& v) {
    return v.halfWidth>=3&&v.halfWidth<=9&&v.shallow>=2&&v.shallow<=5&&v.extra>=2&&v.extra<=5;
}
// Build a fresh, editable reference; the only state is authored geometry.
// The cap is separate from the stepped pocket. The enclosed witness is
// fixed, distinct, and not a physical process or a quality metric.
inline Section layerGallery(const GalleryDrawing& drawing={}) {
    if(!validGalleryBay(drawing.left)||!validGalleryBay(drawing.right))
        throw std::invalid_argument("gallery drawing outside toy bounds");
    constexpr int w=72,h=44,top=12;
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
    bay(18,drawing.left); bay(54,drawing.right);
    for(int x=32;x<40;++x)for(int y=31;y<35;++y)set(x,y,Material::Empty);
    return s;
}
inline std::vector<processes::FeatureWindow> galleryWindows(){
    return {{0,27},{27,45},{45,72}};
}
} // namespace sift::plasma::examples

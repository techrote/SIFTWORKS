// SPDX-License-Identifier: GPL-3.0-only
#include "workflow_layouts.hpp"
#include <stdexcept>

namespace sift::plasma::processes {
std::vector<RegionLayoutPreset> referenceLayouts(const Section& r) {
    if(!r.valid()) throw std::invalid_argument("invalid reference layout section");
    std::vector<RegionLayoutPreset> out{
        {WorkflowLayout::Whole,"Whole reference",{{0,r.width}}}};
    if(r.width>=3) {
        const int a=r.width/3,b=r.width-r.width/3;
        out.push_back({WorkflowLayout::EqualThirds,"Left / middle / right",{{0,a},{a,b},{b,r.width}}});
    }

    // Determine vertical visible reference substrate, not actual exposed-face
    // incidence in an evolved model. Only an exact masked two-band reference
    // gets this geometry-specific grouping. Breadth remains in grid columns.
    std::vector<FeatureWindow> runs;
    bool allColumnsClassified=true;
    for(int x=0;x<r.width;++x) {
        bool visible=false,masked=false;
        for(int y=0;y<r.height;++y) {
            const auto m=r.at(x,y);
            if(m==Material::Empty) continue;
            if(m==Material::Mask) masked=true;
            else if(m!=Material::Film) visible=true;
            break;
        }
        if(!visible&&!masked)allColumnsClassified=false;
        if(visible) {
            if(!runs.empty()&&runs.back().end==x) ++runs.back().end;
            else runs.push_back({x,x+1});
        }
    }
    if(allColumnsClassified&&runs.size()==2&&runs[0].begin>0&&runs[1].end<r.width) {
        const int a=runs[0].end,b=runs[1].begin;
        out.push_back({WorkflowLayout::TwoVisibleBands,"Left band / centre / right band",{{0,a},{a,b},{b,r.width}}});
    }
    return out;
}
} // namespace sift::plasma::processes

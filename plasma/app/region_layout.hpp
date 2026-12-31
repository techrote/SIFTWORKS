// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/session.hpp"
#include "processes/workflow_layouts.hpp"

namespace sift::plasma::app {
using processes::WorkflowLayout;
using processes::RegionLayoutPreset;
inline bool sameWindows(const std::vector<processes::FeatureWindow>& a,
                        const std::vector<processes::FeatureWindow>& b){
    return a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin(),
        [](auto x,auto y){return x.begin==y.begin&&x.end==y.end;});
}
inline const RegionLayoutPreset* findLayout(const std::vector<RegionLayoutPreset>& layouts,WorkflowLayout kind){
    auto i=std::find_if(layouts.begin(),layouts.end(),[kind](const auto& p){return p.kind==kind;});
    return i==layouts.end()?nullptr:&*i;
}
inline bool applyRegionLayout(Session& s,WorkflowLayout kind){
    const auto layouts=processes::referenceLayouts(s.lab().reference());
    const auto* chosen=findLayout(layouts,kind);
    return chosen&&s.setRegions(chosen->windows);
}
inline std::string regionLayoutStatus(const Session& s,const std::vector<RegionLayoutPreset>& layouts){
    if(s.regions().empty())return "No explicit regions (checkpoint sets default)";
    for(const auto& p:layouts)if(sameWindows(s.regions(),p.windows))return p.name;
    return "Custom regions (retained)";
}
inline bool editableRegionSplits(const Session& s){
    const auto& r=s.regions();return r.size()==3&&r[0].end==r[1].begin&&r[1].end==r[2].begin;
}
// Entering edit mode must never replace persisted custom windows.
inline bool enableRegionEditing(Session& s){
    if(s.regions().empty()&&!applyRegionLayout(s,WorkflowLayout::EqualThirds))return false;
    return editableRegionSplits(s);
}
} // namespace sift::plasma::app

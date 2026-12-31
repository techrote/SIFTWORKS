// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../app/session.hpp"

namespace sift::plasma::processes {
// Endpoint agreement, not time, accuracy, quality or matched operating exposure.
// Both endpoints must have the exact same immutable virtual reference (including
// severity and label). Different controls/history are allowed and not normalized.
struct EndpointInfo {
    std::size_t committedEntries=0;
    bool pendingSurface=false;
    bool operator==(const EndpointInfo&) const=default;
};
struct EndpointRegion {
    FeatureWindow window;
    std::uint64_t cells=0, neitherChanged=0, leftOnly=0, rightOnly=0,
        bothAgreeChanged=0, bothDiverge=0, severityDifferent=0;
    // Rows = left endpoint material, columns = right endpoint material.
    std::array<Counts,material_count> transitions{};
};
struct EndpointComparison {
    EndpointInfo left,right;
    bool severityAvailable=false;
    std::vector<EndpointRegion> regions;
};
// Explicit windows are shared by both endpoints, independently of saved UI
// window selections. Gaps are intentional. No resampling or inferred changes.
inline std::optional<EndpointComparison> compareEndpoints(const app::Session& left,
    const app::Session& right,std::span<const FeatureWindow> windows){
    const auto& ref=left.lab().reference();
    if(ref!=right.lab().reference() || windows.empty() || windows.size()>3)return std::nullopt;
    int last=0;
    for(auto w:windows){
        if(w.begin<last||w.end<=w.begin||w.end>ref.width)return std::nullopt;
        last=w.end;
    }
    EndpointComparison out{};
    out.left={left.lab().history().size(),left.pendingSurface()!=nullptr};
    out.right={right.lab().history().size(),right.pendingSurface()!=nullptr};
    const auto& l=left.lab().section();const auto& r=right.lab().section();
    out.severityAvailable=!ref.damage.empty();
    if(l.width!=ref.width||r.width!=ref.width||l.height!=ref.height||r.height!=ref.height||
       (!l.damage.empty())!=out.severityAvailable||(!r.damage.empty())!=out.severityAvailable)
        return std::nullopt;
    for(auto w:windows){
        EndpointRegion row{};row.window=w;
        for(int y=0;y<ref.height;++y)for(int x=w.begin;x<w.end;++x){
            const auto i=static_cast<std::size_t>(y)*ref.width+x;
            const auto a=l.cells[i],b=r.cells[i],base=ref.cells[i];
            const bool la=a!=base,rb=b!=base;
            ++row.cells;++row.transitions[static_cast<unsigned>(a)][static_cast<unsigned>(b)];
            if(!la&&!rb)++row.neitherChanged;
            else if(la&&!rb)++row.leftOnly;
            else if(!la&&rb)++row.rightOnly;
            else if(a==b)++row.bothAgreeChanged;
            else ++row.bothDiverge;
            if(out.severityAvailable&&l.damage[i]!=r.damage[i])++row.severityDifferent;
        }
        out.regions.push_back(row);
    }
    return out;
}
} // namespace sift::plasma::processes

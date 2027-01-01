// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "workflow_readout.hpp"
#include <optional>

namespace sift::plasma::processes {
// Three explicitly provided fictional palette pictures; no inferred history,
// process measurement, recipe, material continuity, or equipment semantics.
enum class TriptychKind : std::uint8_t { Same, FirstOnly, SecondOnly, Returned, ThreeDifferent, Count };
constexpr unsigned triptych_kind_count=static_cast<unsigned>(TriptychKind::Count);
using TriptychCounts=std::array<std::uint64_t,triptych_kind_count>;
struct TriptychRegion {
    FeatureWindow window;
    TriptychCounts counts{};
};
struct PictureTriptych {
    int width=0,height=0;
    std::vector<TriptychKind> kinds;
    TriptychCounts total{};
    std::vector<TriptychRegion> regions;
};
// Compare caller-supplied checkpoints only. A returned colour need not mean
// restored material; unchanged samples do not prove no intervening events.
// Ignore severity: this is explicitly a raw palette comparison.
inline std::optional<PictureTriptych> pictureTriptych(
    const Section& first,const Section& middle,const Section& last,
    std::span<const FeatureWindow> windows){
    if(!first.valid()||!middle.valid()||!last.valid()||
       first.width!=middle.width||first.width!=last.width||
       first.height!=middle.height||first.height!=last.height||
       first.specimen!=middle.specimen||first.specimen!=last.specimen||
       windows.empty()||windows.size()>3)return std::nullopt;
    int end=0;
    for(const auto w:windows){
        if(w.begin<end||w.end<=w.begin||w.end>first.width)return std::nullopt;
        end=w.end;
    }
    PictureTriptych out{};out.width=first.width;out.height=first.height;
    out.kinds.reserve(first.cells.size());
    for(auto w:windows)out.regions.push_back({w,{}});
    for(int y=0;y<out.height;++y)for(int x=0;x<out.width;++x){
        const auto i=std::size_t(y)*out.width+x;
        const auto a=first.cells[i],b=middle.cells[i],c=last.cells[i];
        const auto kind=a==b?(b==c?TriptychKind::Same:TriptychKind::SecondOnly):
            (b==c?TriptychKind::FirstOnly:(a==c?TriptychKind::Returned:TriptychKind::ThreeDifferent));
        const auto k=static_cast<unsigned>(kind);
        out.kinds.push_back(kind);++out.total[k];
        for(auto& r:out.regions)if(x>=r.window.begin&&x<r.window.end)++r.counts[k];
    }
    return out;
}
} // namespace sift::plasma::processes

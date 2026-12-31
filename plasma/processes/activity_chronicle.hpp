// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../app/session.hpp"

namespace sift::plasma::processes {
// An explanatory view of committed virtual grid events, not a record of
// settings selected or elapsed wall time. Ordinary entries carry no exact
// historical mode identity; do not label them as a specific process.
enum class ActivityKind { NoEmission, Removal, Addition, SurfaceCommit, PatternedGrowth, ExchangeRemoval, ExchangeAddition };
enum class BookmarkSide { Unbookmarked, CapturedPrefix, FollowingCapture };
struct ActivityTotals {
    std::uint64_t emitted=0, removed=0, added=0, escaped=0, blocked=0, rejected=0,
        issuedA=0, activatedA=0, emittingEntries=0;
    bool operator==(const ActivityTotals&) const=default;
};
struct ActivitySpan {
    // Zero-based half-open canonical history indices, not steps attempted.
    std::size_t first=0, end=0;
    ActivityKind kind=ActivityKind::NoEmission;
    BookmarkSide side=BookmarkSide::Unbookmarked;
    ActivityTotals totals;
    bool operator==(const ActivitySpan&) const=default;
};
struct ActivityChronicle {
    app::Mode selected;
    std::size_t committedEntries=0;
    std::optional<std::size_t> capturedEntries;
    std::optional<SurfacePhase> pendingSurface;
    std::vector<ActivitySpan> spans;
};
inline ActivityKind activityKind(const HistoryEntry& e){
    if(e.surfaceCommit)return ActivityKind::SurfaceCommit;
    if(e.nanoShape)return ActivityKind::PatternedGrowth;
    if(e.beamState)return e.controls.operation==Operation::Etch?
        ActivityKind::ExchangeRemoval:ActivityKind::ExchangeAddition;
    if(!e.delta.emitted)return ActivityKind::NoEmission;
    return e.controls.operation==Operation::Etch?ActivityKind::Removal:ActivityKind::Addition;
}
inline void sumActivity(ActivityTotals& totals,const HistoryEntry& e){
    const auto& d=e.delta;
    totals.emitted+=d.emitted;totals.removed+=d.etched;totals.added+=d.deposited;
    totals.escaped+=d.escaped;totals.blocked+=d.blocked;totals.rejected+=d.rejected;
    totals.issuedA+=e.emittedA;totals.activatedA+=e.activatedA;
    totals.emittingEntries+=(d.emitted||e.emittedA)?1:0;
}
inline ActivityChronicle observeActivity(const app::Session& session){
    ActivityChronicle out{};out.selected=session.mode();
    const auto& history=session.lab().history();
    out.committedEntries=history.size();
    if(auto p=session.afterEtch())out.capturedEntries=p->history().size();
    if(session.pendingSurface())out.pendingSurface=session.surfacePhase();
    for(std::size_t i=0;i<history.size();++i){
        auto side=!out.capturedEntries?BookmarkSide::Unbookmarked:
            i<*out.capturedEntries?BookmarkSide::CapturedPrefix:BookmarkSide::FollowingCapture;
        const auto kind=activityKind(history[i]);
        if(out.spans.empty()||out.spans.back().side!=side||out.spans.back().kind!=kind)
            out.spans.push_back({i,i,kind,side,{}});
        auto& span=out.spans.back();span.end=i+1;sumActivity(span.totals,history[i]);
    }
    return out;
}
} // namespace sift::plasma::processes

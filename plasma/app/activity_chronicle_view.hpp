// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "processes/activity_chronicle.hpp"
#include <charconv>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace sift::plasma::app {
// A display page, not a persisted view/session field. Grouped history is derived
// once when inspected; at most three spans are shown in any one modal.
inline constexpr std::size_t activityPageSize=3;
inline std::size_t activityPageCount(const processes::ActivityChronicle& c){
    return c.spans.empty()?1:1+(c.spans.size()-1)/activityPageSize;
}
inline std::size_t parseActivityPage(std::string_view token){
    if(token.empty())throw std::runtime_error("activity-chronicle expects latest or a positive page number");
    std::size_t page=0;
    const auto* end=token.data()+token.size();
    const auto result=std::from_chars(token.data(),end,page);
    if(result.ec!=std::errc{}||result.ptr!=end||!page)
        throw std::runtime_error("activity-chronicle expects latest or a positive page number");
    return page;
}
inline const char* activityKindName(processes::ActivityKind k){
    using K=processes::ActivityKind;
    switch(k){
    case K::NoEmission:return "no emission";
    case K::Removal:return "removal";
    case K::Addition:return "addition";
    case K::SurfaceCommit:return "completed surface commit";
    case K::PatternedGrowth:return "tagged patterned growth";
    case K::ExchangeRemoval:return "tagged exchange removal";
    case K::ExchangeAddition:return "tagged exchange addition";
    }
    return "unknown evidence";
}
inline const char* activitySideName(processes::BookmarkSide side){
    using S=processes::BookmarkSide;
    switch(side){
    case S::Unbookmarked:return "no bookmark";
    case S::CapturedPrefix:return "captured prefix";
    case S::FollowingCapture:return "after capture";
    }
    return "unknown";
}
inline std::string activityChronicleText(const processes::ActivityChronicle& c,std::size_t page){
    const auto pages=activityPageCount(c);
    if(!page||page>pages)throw std::runtime_error("activity-chronicle page out of range; view unchanged");
    std::ostringstream o;
    o<<"VIRTUAL ACTIVITY CHRONICLE | grid events, not tool settings or elapsed time"
      <<"\nCURRENT selection: "<<shortName(c.selected)<<" (not executed history)"
      <<"\nACTUAL committed entries: "<<c.committedEntries<<" | grouped spans: "<<c.spans.size();
    if(c.capturedEntries)o<<"\nAfter-etch bookmark: first "<<*c.capturedEntries<<" committed entries.";
    else o<<"\nNo after-etch bookmark.";
    if(c.pendingSurface)o<<"\nPending next surface phase: "<<surfacePhaseName(*c.pendingSurface)<<" (not credited as committed)";
    else o<<"\nNo pending surface phase.";
    o<<"\nPage "<<page<<"/"<<pages<<" | zero-based, half-open committed indices";
    if(c.spans.empty())o<<"\nNo committed spans. Selection and pending phase are not evidence of a commit.";
    const auto first=(page-1)*activityPageSize;
    for(std::size_t i=first;i<c.spans.size()&&i-first<activityPageSize;++i){
        const auto& s=c.spans[i];const auto& t=s.totals;
        o<<"\n["<<s.first<<","<<s.end<<") "<<activityKindName(s.kind)<<" | "<<activitySideName(s.side)
          <<"\n issued/removed/added: "<<t.emitted<<"/"<<t.removed<<"/"<<t.added
          <<" | escaped/blocked/rejected: "<<t.escaped<<"/"<<t.blocked<<"/"<<t.rejected
          <<"\n separate A issued/activated: "<<t.issuedA<<"/"<<t.activatedA
          <<" | emitting entries: "<<t.emittingEntries;
    }
    o<<"\nOrdinary entries carry no inferred historical named-mode identity.";
    return o.str();
}
} // namespace sift::plasma::app

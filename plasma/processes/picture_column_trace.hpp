// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../app/session.hpp"

namespace sift::plasma::processes {
// A unitless drawing-cell ruler along one explicit vertical line. Intervals
// are absolute, half-open row bounds (top to bottom), not measured thickness,
// physical interfaces, material identity or any recommendation for equipment.
// Empty and Mask are ordinary palette entries, never silently discarded.
struct ColumnColourInterval {
    int begin=0,end=0;
    Material colour=Material::Empty;
    bool operator==(const ColumnColourInterval&)const=default;
};
struct ColumnTraceStage {
    std::vector<ColumnColourInterval> intervals;
    Counts cells{};
    bool operator==(const ColumnTraceStage&)const=default;
};
struct ColumnTrace {
    int x=0,begin=0,end=0;
    ColumnTraceStage reference,current;
    std::optional<ColumnTraceStage> bookmarked;
    std::uint64_t changedFromReference=0;
    std::optional<std::uint64_t> changedAtBookmark,changedSinceBookmark;
    std::size_t committedEntries=0;
    bool pendingSurface=false;
    bool operator==(const ColumnTrace&)const=default;
};

inline std::optional<ColumnTrace> pictureColumnTrace(const Section& reference,
    const Section& current,int x,int begin,int end,const Section* bookmark=nullptr){
    // Never clamp or align unlike pictures: a partial observation should be
    // explicit. Ignore valid severity planes; only palette geometry is read.
    auto compatible=[&](const Section& s){
        return s.valid()&&s.width==reference.width&&s.height==reference.height&&
               s.specimen==reference.specimen;
    };
    if(!reference.valid()||!compatible(current)||(bookmark&&!compatible(*bookmark))||
       x<0||x>=reference.width||begin<0||end<=begin||end>reference.height)
        return std::nullopt;
    auto trace=[&](const Section& s){
        ColumnTraceStage stage;
        for(int y=begin;y<end;++y){
            const auto m=s.at(x,y);
            ++stage.cells[unsigned(m)];
            if(!stage.intervals.empty()&&stage.intervals.back().colour==m)
                stage.intervals.back().end=y+1;
            else stage.intervals.push_back({y,y+1,m});
        }
        return stage;
    };
    ColumnTrace out{};
    out.x=x;out.begin=begin;out.end=end;
    out.reference=trace(reference);out.current=trace(current);
    if(bookmark){
        out.bookmarked=trace(*bookmark);
        out.changedAtBookmark=0;out.changedSinceBookmark=0;
    }
    for(int y=begin;y<end;++y){
        const auto a=reference.at(x,y),c=current.at(x,y);
        out.changedFromReference+=a!=c;
        if(bookmark){
            const auto b=bookmark->at(x,y);
            *out.changedAtBookmark+=a!=b;
            *out.changedSinceBookmark+=b!=c;
        }
    }
    return out;
}
inline std::optional<ColumnTrace> observePictureColumnTrace(const app::Session& s,
   int x,int begin,int end){
    const auto* checkpoint=s.afterEtch();
    auto r=pictureColumnTrace(s.lab().reference(),s.lab().section(),x,begin,end,
                             checkpoint?&checkpoint->section():nullptr);
    if(r){r->committedEntries=s.lab().history().size();r->pendingSurface=s.pendingSurface()!=nullptr;}
    return r;
}
} // namespace sift::plasma::processes

// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "film_patch_view.hpp"
#include <map>
#include <utility>

namespace sift::plasma::processes {
// Exact coordinate correspondence between two *explicit* fictional Film-colour
// pictures. IDs are independent snapshot-local row-major patch IDs. A link
// neither tracks material nor establishes when or why a change happened.
// Multiple links show geometric overlap, not an inferred split/merge event.
struct FilmOverlapLink {
    std::size_t before=0,after=0;
    std::uint64_t cells=0;
    bool operator==(const FilmOverlapLink&)const=default;
};
struct FilmOverlapNode {
    std::size_t id=0;
    std::uint64_t cells=0,shared=0;
    std::size_t peers=0;
    bool operator==(const FilmOverlapNode&)const=default;
};
struct FilmOverlapCounts {
    std::uint64_t beforeOnly=0,shared=0,afterOnly=0;
    bool operator==(const FilmOverlapCounts&)const=default;
};
struct FilmOverlapRegion {
    FeatureWindow window;
    FilmOverlapCounts counts;
    std::vector<FilmOverlapLink> links;
};
struct FilmOverlapView {
    int width=0,height=0;
    std::vector<FilmOverlapNode> before,after;
    std::vector<FilmOverlapLink> links; // sorted by (before ID, after ID)
    FilmOverlapCounts counts;
    std::vector<FilmOverlapRegion> regions;
    std::size_t committedEntries=0;
    bool pendingSurface=false;
};

namespace film_overlap_detail {
using Links=std::map<std::pair<std::size_t,std::size_t>,std::uint64_t>;
inline void count(std::size_t a,std::size_t b,FilmOverlapCounts& c,Links& links){
    if(a&&b){++c.shared;++links[{a,b}];}
    else if(a)++c.beforeOnly;
    else if(b)++c.afterOnly;
}
inline std::vector<FilmOverlapLink> list(const Links& links){
    std::vector<FilmOverlapLink> out;out.reserve(links.size());
    for(const auto& [ids,n]:links)out.push_back({ids.first,ids.second,n});
    return out;
}
}

// Observation only. Geometry and IDs are computed over entire pictures;
// selection windows clip link *counts*, never connectivity or node degrees.
// Other palette colours and damage-plane values are deliberately ignored.
inline std::optional<FilmOverlapView> filmPatchOverlap(const Section& before,
    const Section& after,std::span<const FeatureWindow> windows){
    // Validate shape/specimen correspondence before either segmentation.
    if(!before.valid()||!after.valid()||before.width!=after.width||
       before.height!=after.height||before.specimen!=after.specimen)
        return std::nullopt;
    const auto a=filmPatchPicture(before,before,windows);
    if(!a)return std::nullopt;
    const auto b=filmPatchPicture(after,after,windows);
    if(!b)return std::nullopt;
    FilmOverlapView out{};out.width=before.width;out.height=before.height;
    out.before.reserve(a->patches.size());out.after.reserve(b->patches.size());
    for(const auto& p:a->patches)out.before.push_back({p.id,p.cells});
    for(const auto& p:b->patches)out.after.push_back({p.id,p.cells});
    film_overlap_detail::Links all;
    for(std::size_t i=0;i<a->labels.size();++i)
        film_overlap_detail::count(a->labels[i],b->labels[i],out.counts,all);
    out.links=film_overlap_detail::list(all);
    for(const auto& l:out.links){
        auto& x=out.before[l.before-1];auto& y=out.after[l.after-1];
        x.shared+=l.cells;y.shared+=l.cells;++x.peers;++y.peers;
    }
    for(auto w:windows){
        FilmOverlapRegion r{};r.window=w;
        film_overlap_detail::Links local;
        for(int y=0;y<out.height;++y)for(int x=w.begin;x<w.end;++x){
            const auto i=std::size_t(y)*out.width+x;
            film_overlap_detail::count(a->labels[i],b->labels[i],r.counts,local);
        }
        r.links=film_overlap_detail::list(local);out.regions.push_back(std::move(r));
    }
    return out;
}
inline std::optional<FilmOverlapView> observeFilmPatchOverlap(const app::Session& s,
    std::span<const FeatureWindow> windows){
    auto r=filmPatchOverlap(s.lab().reference(),s.lab().section(),windows);
    if(r){r->committedEntries=s.lab().history().size();r->pendingSurface=s.pendingSurface()!=nullptr;}
    return r;
}
} // namespace sift::plasma::processes

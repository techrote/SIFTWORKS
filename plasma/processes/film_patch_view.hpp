// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../app/session.hpp"
#include <algorithm>

namespace sift::plasma::processes {
// A picture segmentation diagnostic: orthogonally joined Film-colour pixels.
// IDs are assigned row-major in each snapshot, not durable object identifiers.
struct FilmPatch {
    std::size_t id=0;
    int left=0,top=0,right=0,bottom=0; // half-open picture bounds
    std::uint64_t cells=0,alsoInReference=0;
    bool operator==(const FilmPatch&)const=default;
};
struct FilmPatchRegion {
    FeatureWindow window;
    std::uint64_t cells=0,alsoInReference=0;
    // Full-picture IDs that intersect this window, even if joined elsewhere.
    std::vector<std::size_t> patchIds;
};
struct FilmPatchView {
    int width=0,height=0;
    std::vector<std::size_t> labels; // 0 for other colours, otherwise patch ID
    std::vector<FilmPatch> patches;
    std::vector<FilmPatchRegion> regions;
    std::size_t committedEntries=0;
    bool pendingSurface=false;
};
// This is solely a fictional grid overlay, not morphology metrology, process
// analysis, chronology, electrical connectivity or inference about equipment.
// A reference match means the same picture coordinate has that colour in both
// images; it does not prove that the same material persisted through history.
inline std::optional<FilmPatchView> filmPatchPicture(const Section& ref,const Section& current,
    std::span<const FeatureWindow> windows){
    if(!ref.valid()||!current.valid()||ref.width!=current.width||ref.height!=current.height||
       ref.specimen!=current.specimen||windows.empty()||windows.size()>3)return std::nullopt;
    int end=0;
    for(auto w:windows){if(w.begin<end||w.end<=w.begin||w.end>ref.width)return std::nullopt;end=w.end;}
    FilmPatchView out{};out.width=current.width;out.height=current.height;
    out.labels.resize(current.cells.size());
    std::vector<std::size_t> queue;
    for(std::size_t i=0;i<current.cells.size();++i){
        if(out.labels[i]||current.cells[i]!=Material::Film)continue;
        const int x=int(i%current.width),y=int(i/current.width);
        FilmPatch p{out.patches.size()+1,x,y,x+1,y+1};
        queue.clear();queue.push_back(i);out.labels[i]=p.id;
        for(std::size_t n=0;n<queue.size();++n){
            const auto j=queue[n];const int xx=int(j%current.width),yy=int(j/current.width);
            ++p.cells;p.alsoInReference+=ref.cells[j]==Material::Film;
            p.left=std::min(p.left,xx);p.top=std::min(p.top,yy);
            p.right=std::max(p.right,xx+1);p.bottom=std::max(p.bottom,yy+1);
            constexpr int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
            for(unsigned d=0;d<4;++d){
                const int nx=xx+dx[d],ny=yy+dy[d];if(!current.inside(nx,ny))continue;
                const auto k=std::size_t(ny)*current.width+nx;
                if(!out.labels[k]&&current.cells[k]==Material::Film){out.labels[k]=p.id;queue.push_back(k);}
            }
        }
        out.patches.push_back(p);
    }
    for(auto w:windows){
        FilmPatchRegion row{};row.window=w;
        std::vector<bool> seen(out.patches.size()+1);
        for(int y=0;y<current.height;++y)for(int x=w.begin;x<w.end;++x){
            const auto k=std::size_t(y)*current.width+x,id=out.labels[k];if(!id)continue;
            ++row.cells;row.alsoInReference+=ref.cells[k]==Material::Film;seen[id]=true;
        }
        for(std::size_t id=1;id<seen.size();++id)if(seen[id])row.patchIds.push_back(id);
        out.regions.push_back(std::move(row));
    }
    return out;
}
inline std::optional<FilmPatchView> observeFilmPatches(const app::Session& s,
    std::span<const FeatureWindow> windows){
    auto r=filmPatchPicture(s.lab().reference(),s.lab().section(),windows);
    if(r){r->committedEntries=s.lab().history().size();r->pendingSurface=s.pendingSurface()!=nullptr;}
    return r;
}
} // namespace sift::plasma::processes

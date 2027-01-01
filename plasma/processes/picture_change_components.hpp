// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../app/session.hpp"
#include <algorithm>

namespace sift::plasma::processes {
// Connected sets of net colour changes in a fictional picture. Unlike the
// rectangular overlay, adjacent different kinds of change share a patch.
// IDs are snapshot-local, assigned in row-major order over the whole picture.
struct ChangeKindCounts {
    std::uint64_t additions=0, removals=0, replacements=0;
    std::uint64_t total() const {return additions+removals+replacements;}
    bool operator==(const ChangeKindCounts&) const=default;
};
struct PictureChangeComponent {
    std::uint32_t id=0;
    int left=0,top=0,right=0,bottom=0;
    ChangeKindCounts counts{};
    bool operator==(const PictureChangeComponent&) const=default;
};
struct PictureChangeComponentRegion {
    FeatureWindow window;
    ChangeKindCounts counts{};
    std::vector<std::uint32_t> componentIds;
};
struct PictureChangeComponents {
    int width=0,height=0;
    std::vector<std::uint32_t> labels;
    std::vector<PictureChangeComponent> components;
    std::vector<PictureChangeComponentRegion> regions;
    std::size_t committedEntries=0;
    bool pendingSurface=false;
};
// Geometry-only snapshot grouping, not an activity history, physical defect,
// process measurement, or evidence that the same material persisted.
// Orthogonal adjacency only; windows clip the census, not connectivity.
inline std::optional<PictureChangeComponents> pictureChangeComponents(
    const Section& ref,const Section& now,std::span<const FeatureWindow> windows){
    if(!ref.valid()||!now.valid()||ref.width!=now.width||ref.height!=now.height||
       ref.specimen!=now.specimen||windows.empty()||windows.size()>3)return std::nullopt;
    int end=0;
    for(auto w:windows){if(w.begin<end||w.end<=w.begin||w.end>ref.width)return std::nullopt;end=w.end;}
    PictureChangeComponents out{};out.width=now.width;out.height=now.height;
    out.labels.resize(now.cells.size());
    auto count=[&](std::size_t i,ChangeKindCounts& c){
        if(ref.cells[i]==Material::Empty)++c.additions;
        else if(now.cells[i]==Material::Empty)++c.removals;
        else ++c.replacements;
    };
    std::vector<std::size_t> queue;
    for(std::size_t i=0;i<now.cells.size();++i){
        if(out.labels[i]||ref.cells[i]==now.cells[i])continue;
        const int x=int(i%now.width),y=int(i/now.width);
        PictureChangeComponent c{std::uint32_t(out.components.size()+1),x,y,x+1,y+1,{}};
        queue.clear();queue.push_back(i);out.labels[i]=c.id;
        for(std::size_t j=0;j<queue.size();++j){
            const auto k=queue[j];const int xx=int(k%now.width),yy=int(k/now.width);
            count(k,c.counts);
            c.left=std::min(c.left,xx);c.right=std::max(c.right,xx+1);
            c.top=std::min(c.top,yy);c.bottom=std::max(c.bottom,yy+1);
            constexpr int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
            for(unsigned d=0;d<4;++d){
                const int nx=xx+dx[d],ny=yy+dy[d];
                if(!now.inside(nx,ny))continue;
                const auto l=std::size_t(ny)*now.width+nx;
                if(!out.labels[l]&&ref.cells[l]!=now.cells[l]){
                    out.labels[l]=c.id;queue.push_back(l);
                }
            }
        }
        out.components.push_back(c);
    }
    for(auto w:windows){
        PictureChangeComponentRegion r{};r.window=w;
        std::vector<bool> seen(out.components.size()+1);
        for(int y=0;y<now.height;++y)for(int x=w.begin;x<w.end;++x){
            const auto i=std::size_t(y)*now.width+x;const auto id=out.labels[i];
            if(id){count(i,r.counts);seen[id]=true;}
        }
        for(std::size_t i=1;i<seen.size();++i)
            if(seen[i])r.componentIds.push_back(std::uint32_t(i));
        out.regions.push_back(std::move(r));
    }
    return out;
}
inline std::optional<PictureChangeComponents> observePictureChangeComponents(
    const app::Session& s,std::span<const FeatureWindow> windows){
    auto r=pictureChangeComponents(s.lab().reference(),s.lab().section(),windows);
    if(r){r->committedEntries=s.lab().history().size();r->pendingSurface=s.pendingSurface()!=nullptr;}
    return r;
}
} // namespace sift::plasma::processes

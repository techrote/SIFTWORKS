// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../app/session.hpp"
#include <algorithm>
#include <cstdint>

namespace sift::plasma::processes {
// Purely geometric labels of the fictional 2D grid. An opening is an Empty
// coordinate joined orthogonally to row zero, not physical transport access.
enum class GridVoid : std::uint8_t { Solid, TopConnected, Enclosed, Count };
constexpr auto gridVoidClasses=static_cast<unsigned>(GridVoid::Count);
using GridCensus=std::array<std::uint64_t,gridVoidClasses>;
struct GridTopology {
    GridCensus cells{};
    std::uint64_t openComponents=0,enclosedComponents=0,largestEnclosed=0;
    bool operator==(const GridTopology&)const=default;
};
struct GridChangeRegion {
    FeatureWindow window;
    // Rows: immutable reference, columns: committed current geometry.
    std::array<GridCensus,gridVoidClasses> transitions{};
};
struct GridVoidView {
    GridTopology reference,current;
    std::size_t committedEntries=0;
    bool pendingSurface=false;
    // Components are counted globally, not independently in clipped windows.
    std::vector<GridChangeRegion> regions;
};

namespace grid_void_detail {
constexpr unsigned id(GridVoid x){return static_cast<unsigned>(x);}
struct Classified { std::vector<GridVoid> labels; GridTopology topology; };
inline Classified classify(const Section& s){
    Classified out{};
    out.labels.assign(s.cells.size(),GridVoid::Solid);
    std::vector<bool> visited(s.cells.size());
    std::vector<std::size_t> q;
    for(std::size_t i=0;i<s.cells.size();++i){
        if(s.cells[i]!=Material::Empty){++out.topology.cells[id(GridVoid::Solid)];continue;}
        if(visited[i])continue;
        q.clear();q.push_back(i);visited[i]=true;
        bool top=false;
        for(std::size_t n=0;n<q.size();++n){
            const auto j=q[n];const int x=int(j%s.width),y=int(j/s.width);
            top|=y==0;
            constexpr int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
            for(unsigned d=0;d<4;++d){
                const int xx=x+dx[d],yy=y+dy[d];
                if(!s.inside(xx,yy))continue;
                const auto k=std::size_t(yy)*s.width+xx;
                if(!visited[k]&&s.cells[k]==Material::Empty){visited[k]=true;q.push_back(k);}
            }
        }
        const auto cls=top?GridVoid::TopConnected:GridVoid::Enclosed;
        out.topology.cells[id(cls)]+=q.size();
        if(top)++out.topology.openComponents;
        else {++out.topology.enclosedComponents;
            out.topology.largestEnclosed=std::max(out.topology.largestEnclosed,std::uint64_t(q.size()));}
        for(auto j:q)out.labels[j]=cls;
    }
    return out;
}
}

// No persisted schema, simulation actions, process law, calibration, operating
// advice or hardware behavior. Windows only select observations; topology is
// evaluated across the complete grid, including beyond selected columns.
inline std::optional<GridVoidView> gridVoidChanges(const Section& ref,const Section& current,
    std::span<const FeatureWindow> windows){
    if(!ref.valid()||!current.valid()||ref.width!=current.width||
       ref.height!=current.height||ref.specimen!=current.specimen||
       windows.empty()||windows.size()>3)return std::nullopt;
    int end=0;for(auto w:windows){
        if(w.begin<end||w.end<=w.begin||w.end>ref.width)return std::nullopt;
        end=w.end;
    }
    const auto a=grid_void_detail::classify(ref),b=grid_void_detail::classify(current);
    GridVoidView out{};out.reference=a.topology;out.current=b.topology;
    for(auto w:windows){
        GridChangeRegion row{};row.window=w;
        for(int y=0;y<ref.height;++y)for(int x=w.begin;x<w.end;++x){
            const auto i=std::size_t(y)*ref.width+x;
            ++row.transitions[grid_void_detail::id(a.labels[i])][grid_void_detail::id(b.labels[i])];
        }
        out.regions.push_back(row);
    }
    return out;
}
inline std::optional<GridVoidView> observeGridVoid(const app::Session& s,
    std::span<const FeatureWindow> windows){
    auto r=gridVoidChanges(s.lab().reference(),s.lab().section(),windows);
    if(r){r->committedEntries=s.lab().history().size();r->pendingSurface=s.pendingSurface()!=nullptr;}
    return r;
}
} // namespace sift::plasma::processes

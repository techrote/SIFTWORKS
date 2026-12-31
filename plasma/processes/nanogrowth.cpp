// SPDX-License-Identifier: GPL-3.0-only
#include "nanogrowth.hpp"
#include <algorithm>
#include <queue>
#include <stdexcept>
#include <utility>
namespace sift::plasma::processes {
NanoGrowth::NanoGrowth(Section start,std::vector<NanoSeed> seeds,std::uint64_t stock)
    :start_(std::move(start)),current_(start_),seeds_(std::move(seeds)),initial_(stock),remaining_(stock){
    if(!start_.valid())throw std::invalid_argument("invalid growth specimen");
    owner_.assign(start_.cells.size(),-1);
    counts_.assign(seeds_.size(),0);
    for(std::size_t i=0;i<seeds_.size();++i){
        auto [x,y]=seeds_[i];
        if(y<1||!start_.inside(x,y)||start_.at(x,y)==Material::Empty||
           start_.at(x,y)==Material::Mask||start_.at(x,y-1)!=Material::Empty)
            throw std::invalid_argument("seed must sit on a specimen surface");
        for(std::size_t j=0;j<i;++j)if(seeds_[i]==seeds_[j])throw std::invalid_argument("duplicate seed");
    }
}
std::vector<bool> NanoGrowth::topAccess()const{
    auto w=current_.width,h=current_.height;
    std::vector<bool> reached(current_.cells.size(),false);
    std::queue<int> pending;
    auto visit=[&](int x,int y){
        if(!current_.inside(x,y))return;
        auto i=y*w+x;
        if(reached[i]||current_.cells[i]!=Material::Empty)return;
        reached[i]=true;pending.push(i);
    };
    for(int x=0;x<w;++x)visit(x,0);
    while(!pending.empty()){
        int i=pending.front();pending.pop();
        int x=i%w,y=i/w;
        visit(x-1,y);visit(x+1,y);visit(x,y-1);visit(x,y+1);
    }
    return reached;
}
int NanoGrowth::candidate(std::size_t s,NanoShape shape,const std::vector<bool>& reached)const{
    auto [x,y]=seeds_[s];
    int w=current_.width,top=y;
    while(top>0 && owner_[(top-1)*w+x]==static_cast<int>(s))--top;
    auto open=[&](int cx,int cy){
        return current_.inside(cx,cy)&&reached[cy*w+cx];
    };
    // The fanned illustrative mode diverts two out of three successful
    // placements to attached, bounded side cells. Axial fallback when no
    // legal side candidate exists. No unsupported free-floating islands.
    if(shape==NanoShape::Fanned && counts_[s]%3!=0 && top<y){
        for(int cy=top;cy<y;++cy){
            for(int side : {counts_[s]%2 ? -1 : 1,counts_[s]%2 ? 1 : -1}){
                for(int radius=1;radius<=2;++radius){
                    const auto cx=x+side*radius, px=x+side*(radius-1);
                    if(!current_.inside(px,cy)||owner_[cy*w+px]!=static_cast<int>(s))break;
                    if(open(cx,cy))return cy*w+cx;
                }
            }
        }
    }
    return open(x,top-1)?(top-1)*w+x:-1;
}
NanoLedger NanoGrowth::advance(unsigned requested,NanoShape shape){
    if(requested>4096 || (shape!=NanoShape::Axial&&shape!=NanoShape::Fanned))
        throw std::invalid_argument("invalid bounded numerical growth step");
    NanoLedger d;
    d.emitted=std::min<std::uint64_t>(requested,remaining_);
    remaining_-=d.emitted;
    if(seeds_.empty())d.unused=d.emitted;
    else for(std::uint64_t i=0;i<d.emitted;++i){
        auto s=next_;
        if(++next_==seeds_.size())next_=0;
        int pos=candidate(s,shape,topAccess());
        if(pos<0){++d.unused;continue;}
        current_.cells[pos]=Material::Film;
        if(!current_.damage.empty())current_.damage[pos]=0;
        owner_[pos]=static_cast<int>(s);++counts_[s];++d.deposited;
    }
    ledger_.emitted+=d.emitted;ledger_.deposited+=d.deposited;ledger_.unused+=d.unused;
    return d;
}
std::vector<NanoSiteMetrics> NanoGrowth::metrics()const{
    std::vector<NanoSiteMetrics> out(seeds_.size());
    for(std::size_t s=0;s<seeds_.size();++s){
        auto [sx,sy]=seeds_[s];
        int lo=sx,hi=sx;
        for(int y=0;y<current_.height;++y)for(int x=0;x<current_.width;++x)
            if(owner_[y*current_.width+x]==static_cast<int>(s)){
                auto& m=out[s];++m.occupied;
                m.height=std::max(m.height,static_cast<unsigned>(sy-y));
                lo=std::min(lo,x);hi=std::max(hi,x);
            }
        if(out[s].occupied)out[s].width=static_cast<unsigned>(hi-lo+1);
    }
    return out;
}
bool NanoGrowth::balanced()const{
    if(!current_.valid()||ledger_.emitted!=ledger_.deposited+ledger_.unused||
       ledger_.emitted!=initial_-remaining_)return false;
    std::vector<unsigned> observed(seeds_.size(),0);
    for(std::size_t i=0;i<owner_.size();++i){
        auto own=owner_[i];
        if(own<0){
            if(start_.cells[i]!=current_.cells[i])return false;
            if(!start_.damage.empty()&&start_.damage[i]!=current_.damage[i])return false;
        }else{
            if(static_cast<std::size_t>(own)>=seeds_.size()||start_.cells[i]!=Material::Empty||
               current_.cells[i]!=Material::Film||(!current_.damage.empty()&&current_.damage[i]))return false;
            ++observed[own];
        }
    }
    std::uint64_t sum=0;
    for(auto n:observed)sum+=n;
    return observed==counts_&&sum==ledger_.deposited;
}
}

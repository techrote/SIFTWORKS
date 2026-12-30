// SPDX-License-Identifier: GPL-3.0-only
#include "deposition.hpp"
#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>

namespace sift::plasma::processes {
DepositionPlan continuousDepositionPlan(ContinuousDeposition mode,unsigned activity){
    if(activity>100 || static_cast<unsigned>(mode)>1) throw std::invalid_argument("deposition controls");
    DepositionPlan p;
    p.controls={Operation::Deposit,activity,0,0};
    p.profile.etchYield.fill(0);
    p.profile.damageBonus.fill(0);
    p.profile.packetsPerStep=120;
    p.profile.depositMaterial=Material::Film;
    p.profile.depositYield=80;
    // Illustrative boundary assumptions: not measured tool properties.
    // Equal numerical emission and aggregate acceptance, different access.
    if(mode==ContinuousDeposition::ParallelPlate){
        p.profile.directFraction=75; p.profile.directSpread=8; p.profile.neutralSpread=80;
    }else{
        p.profile.directFraction=20; p.profile.directSpread=20; p.profile.neutralSpread=85;
    }
    return p;
}
Delta stepContinuousDeposition(Lab& lab,ContinuousDeposition mode,unsigned activity){
    const auto p=continuousDepositionPlan(mode,activity);
    if(!lab.setControls(p.controls)) throw std::logic_error("deposition controls");
    return lab.step(p.profile);
}
std::vector<SurfaceSite> accessibleSurfaceSites(const Section& s){
    if(!s.valid()) throw std::invalid_argument("surface section");
    constexpr auto unreachable=std::numeric_limits<unsigned>::max();
    std::vector<unsigned> distance(s.cells.size(),unreachable);
    std::queue<std::size_t> frontier;
    std::vector<SurfaceSite> sites;
    for(int x=0;x<s.width;++x) if(s.at(x,0)==Material::Empty){
        distance[x]=0; frontier.push(static_cast<std::size_t>(x));
    }
    while(!frontier.empty()){
        const auto at=frontier.front(); frontier.pop();
        const int x=static_cast<int>(at%static_cast<std::size_t>(s.width));
        const int y=static_cast<int>(at/static_cast<std::size_t>(s.width));
        constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
        bool besideSolid=false;
        for(unsigned j=0;j<4;++j){
            const int nx=x+dx[j],ny=y+dy[j];
            if(!s.inside(nx,ny)) continue;
            const auto next=static_cast<std::size_t>(ny)*s.width+nx;
            if(s.cells[next]!=Material::Empty){ besideSolid=true; continue; }
            if(distance[next]==unreachable){
                distance[next]=distance[at]+1;frontier.push(next);
            }
        }
        if(besideSolid) sites.push_back({at,distance[at]});
    }
    std::sort(sites.begin(),sites.end(),[](const SurfaceSite& a,const SurfaceSite& b){
        return a.accessDistance!=b.accessDistance?a.accessDistance<b.accessDistance:a.index<b.index;
    });
    return sites;
}
SurfaceCycle::SurfaceCycle(Section frozenStart,unsigned reachA,unsigned reachB,std::uint64_t a,std::uint64_t b)
    :start_(std::move(frozenStart)),sites_(accessibleSurfaceSites(start_)),remainingA_(a),remainingB_(b){
    constexpr std::uint64_t maxStock=1000000000;
    if(a>maxStock||b>maxStock) throw std::invalid_argument("surface stock");
    for(const auto& site:sites_){
        if(site.accessDistance<=reachA) ++accessibleA_;
        if(site.accessDistance<=reachB) ++accessibleB_;
    }
}
SurfaceDose SurfaceCycle::dose(std::uint64_t requested){
    const bool a=phase_==SurfacePhase::DoseA;
    if(!a&&phase_!=SurfacePhase::DoseB)throw std::logic_error("dose outside exposure");
    auto& remaining=a?remainingA_:remainingB_;
    auto& ledger=a?ledgerA_:ledgerB_;
    const auto room=a?accessibleA_-activated_:std::min(accessibleB_,activated_)-converted_;
    auto& progress=a?activated_:converted_;
    SurfaceDose delta;
    delta.emitted=std::min(requested,remaining);
    delta.accepted=std::min(delta.emitted,static_cast<std::uint64_t>(room));
    delta.unused=delta.emitted-delta.accepted;
    remaining-=delta.emitted;
    progress+=static_cast<std::size_t>(delta.accepted);
    ledger.emitted+=delta.emitted;ledger.accepted+=delta.accepted;ledger.unused+=delta.unused;
    return delta;
}
void SurfaceCycle::endDose(){
    if(phase_==SurfacePhase::DoseA) phase_=SurfacePhase::PurgeA;
    else if(phase_==SurfacePhase::DoseB) phase_=SurfacePhase::PurgeB;
    else throw std::logic_error("endDose outside exposure");
}
void SurfaceCycle::purge(){
    if(phase_==SurfacePhase::PurgeA) phase_=SurfacePhase::DoseB;
    else if(phase_==SurfacePhase::PurgeB) phase_=SurfacePhase::Complete;
    else throw std::logic_error("purge outside purge phase");
}
std::vector<std::size_t> SurfaceCycle::proposedFilmCells()const{
    if(phase_!=SurfacePhase::Complete) throw std::logic_error("unfinished surface cycle");
    std::vector<std::size_t> result;result.reserve(converted_);
    for(std::size_t i=0;i<converted_;++i)result.push_back(sites_[i].index);
    return result;
}
Section SurfaceCycle::materialize(const Section& matchingStart)const{
    if(matchingStart!=start_) throw std::invalid_argument("surface cycle start mismatch");
    auto result=matchingStart;
    for(const auto index:proposedFilmCells()){
        if(result.cells[index]!=Material::Empty) throw std::logic_error("nonempty film candidate");
        result.cells[index]=Material::Film;
        if(!result.damage.empty()) result.damage[index]=0;
    }
    return result;
}
} // namespace sift::plasma::processes

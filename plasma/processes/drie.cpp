// SPDX-License-Identifier: GPL-3.0-only
#include "drie.hpp"
#include <istream>
#include <ostream>
#include <stdexcept>
namespace sift::plasma::processes {
namespace {
constexpr unsigned maxCursorCycles=100000; // canonical Lab history is bounded
unsigned ticks(DeepEtchPhase p,const DeepEtchKnobs& k){
    switch(p){
    case DeepEtchPhase::Coat:return k.coatTicks;
    case DeepEtchPhase::Clear:return k.clearTicks;
    case DeepEtchPhase::Remove:return k.removeTicks;
    case DeepEtchPhase::Continuous:return 1;
    }
    throw std::invalid_argument("phase");
}
bool styleValid(DeepEtchStyle s){return static_cast<unsigned>(s)<=2;}
}
bool DeepEtchKnobs::valid()const{return activity<=100&&coatTicks>=1&&coatTicks<=64&&clearTicks>=1&&clearTicks<=64&&removeTicks>=1&&removeTicks<=64;}
bool validDeepEtchCursor(DeepEtchStyle s,const DeepEtchKnobs& k,const DeepEtchCursor& c){
    if(!styleValid(s)||!k.valid()||c.completedCycles>maxCursorCycles||static_cast<unsigned>(c.phase)>3)return false;
    if(s==DeepEtchStyle::Cyclic){if(c.phase==DeepEtchPhase::Continuous)return false;}
    else if(c.phase!=DeepEtchPhase::Continuous||c.completedCycles!=0)return false;
    return c.phaseTick<ticks(c.phase,k);
}
DeepEtchCursor initialDeepEtchCursor(DeepEtchStyle s){
    if(!styleValid(s))throw std::invalid_argument("style");
    return {0,0,s==DeepEtchStyle::Cyclic?DeepEtchPhase::Coat:DeepEtchPhase::Continuous};
}
DeepEtchPlan deepEtchPlan(DeepEtchStyle s,DeepEtchPhase phase,const DeepEtchKnobs& k){
    if(!validDeepEtchCursor(s,k,{0,0,phase}))throw std::invalid_argument("phase/knobs");
    DeepEtchPlan out;
    out.controls={Operation::Etch,k.activity,100,0};
    auto& p=out.profile;
    p.etchYield.fill(0); p.damageBonus.fill(0);
    p.packetsPerStep=120; p.depositMaterial=Material::Film; p.depositYield=100;
    const auto Si=static_cast<unsigned>(Material::Si), Film=static_cast<unsigned>(Material::Film);
    if(phase==DeepEtchPhase::Coat){
        out.controls.operation=Operation::Deposit;
        p.packetsPerStep=65;p.directFraction=10;p.directSpread=15;p.neutralSpread=85;
    }else if(phase==DeepEtchPhase::Clear){
        // Directional geometric clearing acts on the existing film only.
        p.directFraction=100;p.directSpread=0;p.neutralSpread=0;p.etchYield[Film]=100;
    }else if(s==DeepEtchStyle::SmoothReference){
        // Ideal straight-ray comparison, NOT a cryogenic chemistry solver.
        p.directFraction=100;p.directSpread=0;p.neutralSpread=0;p.etchYield[Si]=100;
    }else{
        // Same Si removal proxy for cyclic and unprotected experiments.
        p.directFraction=70;p.directSpread=5;p.neutralSpread=85;p.etchYield[Si]=100;
    }
    if(!p.valid())throw std::logic_error("invalid deep etch profile");
    return out;
}
Delta stepDeepEtch(Lab& lab,DeepEtchStyle s,const DeepEtchKnobs& k,DeepEtchCursor& c){
    if(!validDeepEtchCursor(s,k,c))throw std::invalid_argument("invalid phase cursor");
    auto next=c;
    if(k.activity&&++next.phaseTick==ticks(c.phase,k)){
        next.phaseTick=0;
        if(c.phase==DeepEtchPhase::Coat)next.phase=DeepEtchPhase::Clear;
        else if(c.phase==DeepEtchPhase::Clear)next.phase=DeepEtchPhase::Remove;
        else if(c.phase==DeepEtchPhase::Remove){
            if(c.completedCycles==maxCursorCycles)throw std::overflow_error("cycles");
            next.phase=DeepEtchPhase::Coat;++next.completedCycles;
        }
    }
    const auto plan=deepEtchPlan(s,c.phase,k);
    if(!lab.setControls(plan.controls))throw std::logic_error("control error");
    auto d=lab.step(plan.profile);
    // A depleted reservoir cannot advance this virtual process phase.
    if(d.emitted)c=next;
    return d;
}
void saveDeepEtchCursor(std::ostream& o,DeepEtchStyle s,const DeepEtchKnobs& k,const DeepEtchCursor& c){
    if(!validDeepEtchCursor(s,k,c))throw std::invalid_argument("cursor");
    o<<"SIFT_DRIE_PHASE 1 "<<static_cast<unsigned>(s)<<' '<<k.activity<<' '<<k.coatTicks<<' '<<k.clearTicks<<' '<<k.removeTicks<<' '<<c.completedCycles<<' '<<c.phaseTick<<' '<<static_cast<unsigned>(c.phase)<<'\n';
    if(!o)throw std::runtime_error("phase save");
}
void loadDeepEtchCursor(std::istream& i,DeepEtchStyle& s,DeepEtchKnobs& k,DeepEtchCursor& c){
    std::string magic;unsigned version,style,phase;DeepEtchKnobs nk;DeepEtchCursor nc;
    if(!(i>>magic>>version>>style>>nk.activity>>nk.coatTicks>>nk.clearTicks>>nk.removeTicks>>nc.completedCycles>>nc.phaseTick>>phase)||magic!="SIFT_DRIE_PHASE"||version!=1||style>2||phase>3)throw std::runtime_error("invalid phase record");
    nc.phase=static_cast<DeepEtchPhase>(phase);const auto ns=static_cast<DeepEtchStyle>(style);
    if(!validDeepEtchCursor(ns,nk,nc))throw std::runtime_error("invalid phase state");
    s=ns;k=nk;c=nc;
}
}

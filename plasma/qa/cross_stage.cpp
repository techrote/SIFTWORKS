// SPDX-License-Identifier: GPL-3.0-only
#include "model/lab.hpp"
#include "processes/drie.hpp"
#include "processes/ppde.hpp"
#include "examples/silicon_trench.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::processes;
using namespace sift::plasma::examples;
namespace {
unsigned checks=0;
void check(bool b,const char* name){if(!b)throw std::runtime_error(name); ++checks;std::cout<<"PASS "<<name<<'\n';}
std::string save(const Lab& l){std::ostringstream s;l.save(s);return s.str();}
Lab load(const std::string& bytes){std::istringstream s(bytes);return Lab::load(s);}
constexpr auto E=Material::Empty,S=Material::SiC,F=Material::Film;
constexpr unsigned id(Material m){return static_cast<unsigned>(m);}
}
int main()try{
    auto style=DeepEtchStyle::Cyclic;
    DeepEtchKnobs k{100,1,1,1};
    const auto f=siliconTrenches();
    Lab partial(f.section,42,1,1);
    auto c=initialDeepEtchCursor(style);
    auto coat=stepDeepEtch(partial,style,k,c);
    check(coat.emitted==1&&c.phase==DeepEtchPhase::Clear&&partial.filmRemaining()==0,"partial film packet supply advances exactly one emitting tick");
    check(partial.ledger().acceptedFilm==coat.deposited&&partial.ledger().added[id(F)]==coat.deposited,"partial film accounting");
    auto clear=stepDeepEtch(partial,style,k,c);
    check(clear.emitted==1&&c.phase==DeepEtchPhase::Remove&&partial.etchRemaining()==0,"partial clear supply advances exactly one emitting tick");
    auto blocked=stepDeepEtch(partial,style,k,c);
    check(!blocked.emitted&&c.phase==DeepEtchPhase::Remove&&c.completedCycles==0&&partial.balanced(),"exhausted remove cannot counterfeit completed cycle");
    std::ostringstream cursorBytes;saveDeepEtchCursor(cursorBytes,style,k,c);
    auto resumed=load(save(partial));
    DeepEtchStyle rs=DeepEtchStyle::Unprotected;DeepEtchKnobs rk{};DeepEtchCursor rc{};
    std::istringstream ci(cursorBytes.str());loadDeepEtchCursor(ci,rs,rk,rc);
    auto blocked2=stepDeepEtch(resumed,rs,rk,rc);stepDeepEtch(partial,style,k,c);
    check(!blocked2.emitted&&rc==c&&save(resumed)==save(partial),"depleted boundary exact resume");
    // A cursor record is only standalone syntax; the future wrapper must bind it to its own history.
    std::istringstream unrelated("SIFT_DRIE_PHASE 1 0 100 1 1 1 1 0 0\n");
    loadDeepEtchCursor(unrelated,rs,rk,rc);
    check(validDeepEtchCursor(rs,rk,rc)&&rc.completedCycles==1&&c.completedCycles==0,"independently valid but mismatched cursor must be caught by future session envelope");
    // Low nonzero virtual controls can be quantized; distinguish no packet from physical failure.
    Lab low(f.section,42,100,100);
    auto lowC=initialDeepEtchCursor(style);
    auto lowK=k;lowK.activity=1;
    const auto lowD=stepDeepEtch(low,style,lowK,lowC);
    std::cout<<"activity=1 coat emitted="<<lowD.emitted<<" cursorPhase="<<unsigned(lowC.phase)<<'\n';
    check(low.balanced()&&low.ledger().emittedFilm==lowD.emitted&&
          ((lowD.emitted&&lowC.phase==DeepEtchPhase::Clear)||(!lowD.emitted&&lowC.phase==DeepEtchPhase::Coat)),
          "quantized supply reported consistently by history and phase");
    // Stage C + Stage D share actual material, damage and separate packet stocks.
    Section section{1,5,"Synthetic shared damage and film",{E,E,S,S,S},{0,0,255,127,0}};
    Lab cross(section,123,10,2);
    auto p=deepEtchPlan(style,DeepEtchPhase::Coat,k);
    p.profile.packetsPerStep=1;p.profile.directFraction=100;p.profile.directSpread=0;p.profile.neutralSpread=0;
    check(cross.setControls(p.controls)&&cross.step(p.profile).deposited==1&&cross.section().at(0,1)==F,"actual film on damaged specimen");
    auto polish=polishLaw({100,100},true);
    auto pp=polish.transport;pp.damageBonus=polish.damageBonus;pp.packetsPerStep=1;pp.directFraction=100;pp.directSpread=0;pp.neutralSpread=0;
    check(cross.setControls(polish.controls)&&cross.step(pp).blocked==1&&cross.section().damageAt(0,2)==255,"polish cannot see through intact film");
    auto beforeClear=save(cross);auto twin=load(beforeClear);check(save(twin)==beforeClear,"retained film plus v2 damage and selective history roundtrip");
    auto wipe=deepEtchPlan(style,DeepEtchPhase::Clear,k);wipe.profile.packetsPerStep=1;
    for(auto* l:{&cross,&twin}){
        l->setControls(wipe.controls);check(l->step(wipe.profile).etched==1&&l->section().at(0,1)==E&&l->section().damageAt(0,2)==255,"clearing removes film only; buried damage unchanged");
        l->setControls(polish.controls);check(l->step(pp).etched==1&&l->section().at(0,2)==E&&l->section().damageAt(0,3)==127,"revealed high severity cell removed; buried bin retained");
    }
    check(save(cross)==save(twin)&&cross.balanced()&&cross.ledger().removed[id(F)]==1&&cross.ledger().removed[id(S)]==1&&cross.ledger().added[id(F)]==1,"cross-operation ledger and uninterrupted/resumed bytes agree");
    auto d=cross.diagnostics();check(d.damagedCells==1&&d.severitySum==127&&d.referenceSeveritySum==382&&d.damageDepthBins[1]==1,"diagnostic remains original-top-relative after film clearing and actual recession");
    // Film geometry can visually smooth a surface without removing any damaged material.
    Section stepped{2,4,"Synthetic uneven surface",{E,E,S,E,S,S,S,S},{0,0,255,0,127,255,0,0}};
    Lab coated(stepped,91,0,100);
    auto before=coated.diagnostics();
    auto fill=p.profile;fill.packetsPerStep=40;
    coated.setControls(p.controls);coated.step(fill);
    auto after=coated.diagnostics();
    check(before.surfaceRange==1&&after.surfaceRange==0&&before.severitySum==after.severitySum&&coated.ledger().removed[id(S)]==0&&coated.balanced(),
          "non-mask surface range includes film; flat outer coating does not imply polished substrate");
    std::cout<<checks<<" independent cross-stage checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}

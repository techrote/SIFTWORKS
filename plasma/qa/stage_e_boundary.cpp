// SPDX-License-Identifier: GPL-3.0-only
#include "model/lab.hpp"
#include "processes/deposition.hpp"
#include <algorithm>
#include <limits>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void check(bool b,const char* label){if(!b)throw std::runtime_error(label);++checks;std::cout<<"PASS "<<label<<'\n';}
template<class F>void rejects(F f,const char* label){bool caught=false;try{f();}catch(const std::exception&){caught=true;}check(caught,label);}
constexpr auto E=Material::Empty,S=Material::GaN,F=Material::Film;
constexpr auto ALL=std::numeric_limits<unsigned>::max();
void finish(SurfaceCycle& c){c.dose(1000);c.endDose();c.purge();c.dose(1000);c.endDose();c.purge();}
Section pocket(bool sealed){
    Section s{7,9,"Pocket with one-cell neck",std::vector<Material>(63,S),std::vector<std::uint8_t>(63,0)};
    auto clear=[&](int x,int y){s.cells[y*7+x]=E;};
    for(int x=0;x<7;++x)clear(x,0);
    for(int y=1;y<=3;++y)clear(3,y);
    for(int y=4;y<=6;++y)for(int x=2;x<=4;++x)clear(x,y);
    s.damage[7*7+3]=173; // model severity underneath chamber
    if(sealed)s.cells[1*7+3]=F;
    return s;
}
unsigned pocketFilm(const Section& s){
    unsigned n=0;for(int y=4;y<=6;++y)for(int x=2;x<=4;++x)n+=s.at(x,y)==F;return n;
}
std::string save(const Lab& l){std::ostringstream s;l.save(s);return s.str();}
}
int main()try{
    auto open=pocket(false),sealed=pocket(true);
    check(open.valid()&&sealed.valid(),"matched open/closed pocket valid");
    SurfaceCycle a(open,ALL,ALL,1000,1000),b(sealed,ALL,ALL,1000,1000);
    finish(a);finish(b);
    const auto coat=a.materialize(open),blocked=b.materialize(sealed);
    const auto n=pocketFilm(coat);
    check(n==7&&pocketFilm(blocked)==0,"saturated open pocket coats perimeter; one-cell blocked neck excludes entire chamber");
    check(coat.at(3,1)==F&&coat.at(3,5)==E,"frozen cycle closes mouth but leaves central cavity");
    check(a.converted()==a.ledgerB().accepted&&b.converted()==b.ledgerB().accepted,"staged conversion counts agree with B ledger");
    check(coat.damage==open.damage&&blocked.damage==sealed.damage,"coating preserves underlying severity plane");
    SurfaceCycle after(coat,ALL,ALL,1000,1000);finish(after);
    auto thicker=after.materialize(coat);
    check(pocketFilm(thicker)==n&&thicker.at(3,5)==E,"new cycle recomputes accessibility and cannot coat newly isolated cavity");
    SurfaceCycle scarce(open,1,ALL,1000,1000);finish(scarce);
    auto plug=scarce.materialize(open);
    check(plug.at(3,1)==F&&pocketFilm(plug)==0,"limited first half-reaction plugs mouth before deep pocket coats");
    SurfaceCycle retry(plug,ALL,ALL,1000,1000);finish(retry);
    check(pocketFilm(retry.materialize(plug))==0,"later excess exposure cannot reverse closed access");
    rejects([&]{a.materialize(sealed);},"staged proposal rejects geometry from other section");
    auto damaged=open;damaged.damage[52]=174;
    rejects([&]{a.materialize(damaged);},"staged proposal rejects severity-only mismatch");
    // A deterministic canonical one-packet control, not a physical recipe.
    Section tiny{1,5,"Canonical same-section boundary",{E,E,S,S,S},{0,0,127,255,0}};
    Lab canonical(tiny,93,10,10);
    SurfaceCycle frozen(canonical.section(),ALL,ALL,10,10);finish(frozen);
    auto plan=continuousDepositionPlan(ContinuousDeposition::ParallelPlate,100);
    plan.profile.packetsPerStep=1;plan.profile.directFraction=100;plan.profile.directSpread=0;plan.profile.neutralSpread=0;plan.profile.depositYield=100;
    check(canonical.setControls(plan.controls),"canonical deposition control valid");
    auto d=canonical.step(plan.profile);
    check(d.deposited==1&&canonical.section().at(0,1)==F&&canonical.balanced(),"canonical deposition changes actual proposal start");
    const auto before=save(canonical);
    rejects([&]{frozen.materialize(canonical.section());},"staged plan cannot overwrite canonical changed start");
    check(save(canonical)==before,"stale rejection leaves canonical bytes and ledger unchanged");
    SurfaceCycle revised(canonical.section(),ALL,ALL,10,10);finish(revised);
    auto proposal=revised.materialize(canonical.section());
    check(proposal.at(0,0)==F&&canonical.section().at(0,0)==E&&canonical.ledger().acceptedFilm==1,"pure proposal distinct from canonical film accounting");
    canonical.reset();
    check(canonical.section()==tiny&&canonical.tick()==0&&canonical.ledger().acceptedFilm==0&&canonical.balanced(),"canonical reset restores start and inventories");
    // Current pure geometry proposal has no token of sample/run identity. Engine must
    // independently bind an active cycle to current Lab session/revision, even if reset 
    // or another operation has restored identical bytes.
    check(frozen.materialize(canonical.section()).at(0,1)==F,"documented geometry-only equality after reset; no session binding yet");
    std::cout<<"Open pocket perimeter="<<n<<" blocked pocket=0 saturated sites "<<a.converted()<<"/"<<b.converted()<<" checks="<<checks<<'\n';
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}



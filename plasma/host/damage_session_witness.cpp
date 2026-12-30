// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include <iostream>
#include <sstream>
using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);++checks;std::cout<<"PASS "<<name<<'\n';}
template<class T>std::string save(const T& x){std::ostringstream out;x.save(out);return out.str();}
bool rejects(std::string bytes){try{std::istringstream in(bytes);(void)Lab::load(in);return false;}catch(...){return true;}}
constexpr auto E=Material::Empty,S=Material::SiC,M=Material::Mask,F=Material::Film;
constexpr auto mid(Material m){return static_cast<unsigned>(m);}
}
int main()try{
    Section brief{1,4,"Damage lip",{E,S,S,S},{0,255,127,0}};
    check(brief.valid()&&brief.damageAt(0,1)==255,"aligned damage plane");
    auto invalid=brief;invalid.damage.pop_back();check(!invalid.valid(),"wrong size rejected");
    invalid=brief;invalid.damage[0]=1;check(!invalid.valid(),"Empty damage rejected");
    invalid=brief;invalid.cells[1]=M;check(!invalid.valid(),"Mask damage rejected");
    Lab lab(brief,19,20,20);
    SourceProfile p;p.packetsPerStep=1;p.directFraction=100;p.directSpread=0;p.neutralSpread=0;p.etchYield.fill(0);
    p.damageBonus[mid(S)]=100;p.depositYield=100;
    auto c=lab.controls();c.source=100;lab.setControls(c);
    auto first=lab.step(p);
    check(first.etched==1&&lab.section().at(0,1)==E&&lab.section().damageAt(0,1)==0&&lab.section().damageAt(0,2)==127,"actual damaged surface removal clears only its severity; underlying survives");
    c.operation=Operation::Deposit;lab.setControls(c);auto dep=lab.step(p);
    check(dep.deposited==1&&lab.section().at(0,1)==F&&lab.section().damageAt(0,1)==0&&lab.section().damageAt(0,2)==127&&lab.balanced(),"deposition begins undamaged above retained damaged substrate");
    auto bytes=save(lab);check(bytes.rfind("SIFT_PLASMA 2\n",0)==0,"damage snapshot v2");
    std::istringstream in(bytes);auto resumed=Lab::load(in);check(save(resumed)==bytes,"exact v2 save/reopen");
    check(resumed.history().front().profile.damageBonus[mid(S)]==100,"serialized history retains damage sensitivity");
    resumed.step(p);lab.step(p);check(save(resumed)==save(lab),"actual next deposition continuation exact");
    lab.reset();check(lab.section()==lab.reference()&&lab.section().damage==brief.damage,"reset restores original severity plane");
    auto bad=save(lab);auto at=bad.find("ff\n7f\n");check(at!=std::string::npos,"severity fixture in v2");
    // corrupt live damage in unchanged history with same material occupancy
    at=bad.find("ff\n7f\n",at+1);check(at!=std::string::npos,"second live severity fixture");
    bad.replace(at,2,"fe");check(rejects(bad),"zero-history severity mutation rejected");
    invalid=brief;auto invalidP=p;invalidP.damageBonus[mid(M)]=100;check(!invalidP.valid(),"protected mask bonus rejected");
    invalidP=p;invalidP.damageBonus[mid(S)]=101;check(!invalidP.valid(),"out of range bonus rejected");
    Lab prior;std::string v1=save(prior);check(v1.rfind("SIFT_PLASMA 1\n",0)==0,"old no-damage snapshots remain v1");
    std::istringstream old(v1);check(save(Lab::load(old))==v1,"old v1 exact compatibility");

    Session ordinary,selective;
    ordinary.sample(Sample::SiCDamaged);selective.sample(Sample::SiCDamaged);
    ordinary.select(Mode::PolishOrdinary);selective.select(Mode::PolishSelective);
    check(!ordinary.knob(1,99)&&!selective.knob(2,99)&&selective.knob(1,75),"polish control roles");
    ordinary.knob(0,100);selective.knob(0,100);
    auto a=ordinary.runPolishEndpoint(300),b=selective.runPolishEndpoint(300);
    auto da=ordinary.lab().diagnostics(),db=selective.lab().diagnostics();
    check(a.reached&&b.reached&&a.accepted==300&&b.accepted==300&&da.severitySum>db.severitySum&&ordinary.lab().balanced()&&selective.lab().balanced(),"equal actual removed-cell endpoint selective severity residual lower");
    std::cout<<"Session same 300 cells: emitted "<<a.emitted<<"/"<<b.emitted<<"; severity "<<da.severitySum<<" -> "<<db.severitySum<<"; damaged "<<da.damagedCells<<" -> "<<db.damagedCells<<'\n';
    const auto origin=examples::polishedSiC();
    auto metric=examples::damageMetrics(origin,selective.lab().section(),selective.lab().section().damage);
    check(metric.surfaceRange==db.surfaceRange&&metric.severitySum==db.severitySum&&metric.damagedCells==db.damagedCells&&db.referenceSeveritySum>db.severitySum,"display severity/range derived from actual fixture geometry");
    check(save(selective).rfind("SIFT_PLASMA_SESSION 2\n",0)==0,"extended mode wrapper v2");
    selective.knob(1,81);auto sessionBytes=save(selective);std::istringstream sessionIn(sessionBytes);bool legacy=true;auto restored=Session::load(sessionIn,legacy);
    check(!legacy&&restored.mode()==Mode::PolishSelective&&restored.knobs().bias==81&&save(restored)==sessionBytes,"pending selective settings and damage snapshot persisted");
    selective.step();restored.step();check(save(selective)==save(restored),"next actual selective action matches after reopen");
    Session cleanA,cleanB;cleanA.sample(Sample::SiCClean);cleanB.sample(Sample::SiCClean);
    cleanA.select(Mode::PolishOrdinary);cleanB.select(Mode::PolishSelective);cleanA.knob(0,100);cleanB.knob(0,100);
    auto x=cleanA.runPolishEndpoint(300),y=cleanB.runPolishEndpoint(300);
    check(x.reached&&y.reached&&x.emitted==y.emitted&&cleanA.lab().section()==cleanB.lab().section(),"undamaged equal-removal contrast identical");
    Session sealed;sealed.sample(Sample::SiCSealed);sealed.select(Mode::PolishSelective);sealed.knob(0,0);
    auto blocked=sealed.runPolishEndpoint(300);check(!blocked.reached&&blocked.emitted==0&&sealed.lab().section()==sealed.lab().reference(),"source-zero endpoint not falsely claimed");
    Session nonSiC;nonSiC.select(Mode::PolishSelective);nonSiC.step();nonSiC.select(Mode::CobraICP);
    check(save(nonSiC).rfind("SIFT_PLASMA_SESSION 2\n",0)==0,"damage-aware history forces wrapper v2 even on undamaged reference");
    std::cout<<checks<<" engine damage/session checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}

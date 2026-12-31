// SPDX-License-Identifier: GPL-3.0-only
#include "app/experiment_card.hpp"
#include <iostream>
using namespace sift::plasma;
using namespace sift::plasma::app;
unsigned checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string snap(const Session& s){std::ostringstream o;s.save(o);return o.str();}
bool has(const std::string& s,const std::string& k){return s.find(k)!=std::string::npos;}
int main(){try{
    Session s;s.sample(Sample::Mesa);check(s.setRegions({{0,11},{30,70}}),"custom windows");
    CardPlan p;auto original=snap(s);
    check(p.set(s,1,1),"explicit plan");
    check(snap(s)==original,"plan no mutation");
    check(!p.set(s,100,0)&&snap(s)==original,"invalid choice no mutation");
    auto card=experimentCardText(s,p);
    check(has(card,"PLAN (view only)")&&has(card,"CURRENT mode selection")&&has(card,"ACTUAL retained history"),"distinct evidence labels");
    check(has(card,"removal turns 0")&&has(card,"removed 0"),"no false evidence");
    check(s.select(Mode::ReferenceEtch),"different actual prep");
    s.step();auto after=snap(s);auto old=p.resolve(*examples::experimentTemplate(s.lab().reference()));
    check(s.select(old.preparation),"chosen prep selected but not run");
    auto mixed=experimentCardText(s,p);check(has(mixed,"not proof of the card's named modes"),"not mode provenance");
    check(has(mixed,"removal turns 1")&&has(mixed,"film turns 0"),"actual history counts");
    check(s.captureAfterEtch(),"checkpoint manually selected");
    check(s.select(Mode::ReferenceDeposit),"different actual coating");s.step();
    check(s.select(old.coating),"chosen coating not necessarily run");
    auto existing=experimentCardText(s,p);check(has(existing,"Review existing history")&&has(existing,"film turns 1"),"existing history advisory");
    check(has(existing,"Frozen checkpoint: step 1"),"checkpoint evidence");
    auto saved=snap(s);p.clear();check(snap(s)==saved,"clear view only");
    bool legacy=true;std::istringstream in(saved);auto restored=Session::load(in,legacy);
    check(!legacy&&snap(restored)==saved,"exact persisted history");
    check(experimentCardText(restored,p)==experimentCardText(s,p),"reopen equivalent default view");
    check(snap(restored)==saved,"inspection read only");
    Session sealed;sealed.sample(Sample::SealedMesa);
    check(sealed.select(Mode::ReferenceEtch)&&sealed.knob(0,0),"zero-source control");
    sealed.step();auto control=experimentCardText(sealed,p);
    check(has(control,"zero-change turns 1")&&has(control,"removed 0")&&has(control,"Sealed comparison"),"sealed zero change not completion");
    check(has(control,"bookmark is not proof"),"safe bookmark label");
    Session unavailable;unavailable.sample(Sample::Coating);auto a=snap(unavailable);
    check(!p.set(unavailable,0,0)&&has(experimentCardText(unavailable,p),"No experiment card")&&snap(unavailable)==a,"unavailable no mutation");
    std::cout<<"Experiment card UI policy PASS "<<checks<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}

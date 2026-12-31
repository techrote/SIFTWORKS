// SPDX-License-Identifier: GPL-3.0-only
#include "app/region_layout.hpp"
#include "app/workflow_report.hpp"
#include <iostream>
#include <sstream>
using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string snapshot(const Session& s){std::ostringstream out;s.save(out);return out.str();}
std::string labBytes(const Lab& lab){std::ostringstream out;lab.save(out);return out.str();}
std::string report(const Session& s){std::ostringstream out;writeWorkflowReport(s,out);return out.str();}
std::string label(const Session& s){return regionLayoutStatus(s,processes::referenceLayouts(s.lab().reference()));}
}
int main(){try{
    Session s;s.sample(Sample::Mesa);auto before=labBytes(s.lab());
    check(label(s).find("No explicit")==0,"no implicit selection");
    check(applyRegionLayout(s,WorkflowLayout::TwoVisibleBands),"visible bands available");
    check(sameWindows(s.regions(),{{0,30},{30,55},{55,96}}),"geometry exact");
    check(label(s)=="Left band / centre / right band","selected label");
    check(labBytes(s.lab())==before,"readout only");
    check(enableRegionEditing(s)&&s.shiftRegionBoundary(31),"custom split");
    check(label(s)=="Custom regions (retained)","custom label");
    auto custom=s.regions();
    check(enableRegionEditing(s)&&sameWindows(s.regions(),custom),"reenter preserves edited windows");
    check(s.select(Mode::ReferenceEtch),"baseline toy operation");s.step();check(s.captureAfterEtch(),"checkpoint accepted");
    check(sameWindows(s.regions(),custom),"checkpoint retains custom");
    check(s.select(Mode::ReferenceDeposit),"continue same specimen");s.step();
    check(s.lab().balanced()&&s.lab().ledger().acceptedFilm>0,"finite canonical deposition");
    auto payload=snapshot(s),csv=report(s),current=labBytes(s.lab()),frozen=labBytes(*s.afterEtch());
    bool legacy=true;std::istringstream in(payload);auto rt=Session::load(in,legacy);
    check(!legacy&&snapshot(rt)==payload&&report(rt)==csv,"exact custom saved and report");
    check(label(rt)=="Custom regions (retained)","reopen label reflects real windows");
    check(applyRegionLayout(rt,WorkflowLayout::Whole),"explicit whole");
    check(!enableRegionEditing(rt)&&sameWindows(rt.regions(),{{0,96}}),"whole never silently replaced");
    check(labBytes(rt.lab())==current&&labBytes(*rt.afterEtch())==frozen,"no geometry or checkpoint edit");
    check(rt.workflow().size()==1,"one measurement region");
    check(applyRegionLayout(rt,WorkflowLayout::EqualThirds)&&rt.workflow().size()==3,"explicit thirds");
    check(labBytes(rt.lab())==current,"repartition retains actual specimen");
    check(rt.setRegions({{0,18},{50,96}}),"custom gapped regions");
    auto gapped=snapshot(rt);
    check(!enableRegionEditing(rt)&&snapshot(rt)==gapped,"gapped regions retained");
    check(label(rt)=="Custom regions (retained)","gapped label");
    Session sealed;sealed.sample(Sample::SealedMesa);
    check(applyRegionLayout(sealed,WorkflowLayout::EqualThirds),"sealed thirds");
    auto sealedBefore=snapshot(sealed);
    check(!applyRegionLayout(sealed,WorkflowLayout::TwoVisibleBands)&&snapshot(sealed)==sealedBefore,"unavailable layout no mutation");
    check(findLayout(processes::referenceLayouts(sealed.lab().reference()),WorkflowLayout::TwoVisibleBands)==nullptr,"unavailable in listing");
    Session fresh;check(enableRegionEditing(fresh)&&editableRegionSplits(fresh),"unconfigured edit can establish defaults");
    fresh.reset();check(fresh.regions().empty(),"explicit trial reset clears regions");
    std::cout<<"Region UI policy witness PASS "<<checks<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

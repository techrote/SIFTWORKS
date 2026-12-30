// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include <iostream>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned n=0;
void check(bool ok,const char* label){if(!ok)throw std::runtime_error(label);++n;std::cout<<"PASS "<<label<<'\n';}
std::string saved(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Session restored(const std::string& bytes){std::istringstream i(bytes);bool legacy=true;auto ret=Session::load(i,legacy);if(legacy)throw std::runtime_error("unexpected legacy");return ret;}
bool rejected(const std::string& bytes){try{restored(bytes);return false;}catch(const std::runtime_error&){return true;}}
}
int main()try{
    Session s;s.sample(Sample::Trench);check(s.select(Mode::CyclicDRIE)&&s.knob(0,100),"fresh Si cycle select");
    check(!s.knob(1,50)&&!s.knob(2,50),"phase direction/spread cannot be manually contradicted");
    check(s.deepCursor().phase==DeepEtchPhase::Coat&&s.remaining()==s.lab().filmRemaining(),"coat uses finite film reservoir");
    auto d=s.step();check(d.deposited>0&&s.deepCursor().phaseTick==1,"actual first coating");
    s.knob(0,0);auto held=s.deepCursor();d=s.step();check(!d.emitted&&s.deepCursor()==held,"source zero does not advance phase");
    s.knob(0,100);s.step();check(s.deepCursor().phase==DeepEtchPhase::Clear&&s.remaining()==s.lab().etchRemaining(),"actual emitted coat steps reach clear");
    s.step();check(s.deepCursor().phaseTick==1,"interrupted clearing cursor");
    auto bytes=saved(s);auto r=restored(bytes);
    check(bytes.starts_with("SIFT_PLASMA_SESSION 3")&&saved(r)==bytes,"exact v3 reopened at phase interruption");
    auto different=bytes;auto pos=different.find("SIFT_DRIE_PHASE ");auto end=different.find('\n',pos);
    check(pos!=std::string::npos&&end!=std::string::npos,"distinct cursor envelope");
    std::ostringstream cursor;
    auto bad=s.deepCursor();bad.phaseTick=2;saveDeepEtchCursor(cursor,DeepEtchStyle::Cyclic,{100,2,4,6},bad);
    auto line=cursor.str();line.pop_back();different.replace(pos,end-pos,line);
    check(rejected(different),"standalone valid but wrong phase cursor rejected");
    for(unsigned i=0;i<30;i++){s.step();r.step();}
    check(saved(s)==saved(r)&&s.lab().balanced()&&s.deepCursor().completedCycles==2,"exact uninterrupted and resumed geometry/history");
    check(s.lab().ledger().removed[unsigned(Material::Film)]>0&&s.lab().ledger().removed[unsigned(Material::Si)]>0,"real film removal and silicon removal");
    check(s.trenchMetrics().has_value()&&s.trenchMetrics()->siRemoved>0&&s.trenchMetrics()->maskLost==0,"actual trench geometry readback");
    auto before=saved(s);check(!s.select(Mode::ReferenceEtch)&&!s.select(Mode::UnprotectedDRIE)&&saved(s)==before,"mid-trial mode changes rejected without lost geometry");
    check(s.select(Mode::CyclicDRIE)&&saved(s)==before,"same-mode selection does not reset cursor");
    s.reset();check(s.lab().section()==s.lab().reference()&&s.lab().tick()==0&&s.deepCursor()==initialDeepEtchCursor(DeepEtchStyle::Cyclic),"reset restores material/history/cursor");
    check(s.select(Mode::UnprotectedDRIE),"fresh alternative control selectable");s.knob(0,100);for(int j=0;j<12;j++)s.step();check(s.lab().ledger().acceptedFilm==0&&s.lab().ledger().removed[unsigned(Material::Si)]>0,"unprotected arm actual Si removal; no new film");
    s.reset();check(s.select(Mode::SmoothDRIE),"fresh directional control selectable");s.knob(0,100);for(int j=0;j<12;j++)s.step();
    check(s.lab().ledger().acceptedEtch>0&&s.trenchMetrics()->maskLost==0&&s.deepCursor().phase==DeepEtchPhase::Continuous,"straight-ray arm works");
    s.reset();s.sample(Sample::SealedTrench);check(s.select(Mode::CyclicDRIE),"sealed control selectable");for(int j=0;j<24;j++)s.step();check(s.trenchMetrics()->siRemoved==0&&s.lab().balanced(),"sealed specimen protects substrate");
    s.reset();check(s.select(Mode::ReferenceEtch)&&restored(saved(s)).mode()==Mode::ReferenceEtch,"v3 remembers deep controls with legacy selected mode");
    Section stepped{2,4,"coating range control",{Material::Empty,Material::Empty,Material::SiC,Material::Empty,Material::SiC,Material::SiC,Material::SiC,Material::SiC},{0,0,255,0,127,255,0,0}};
    Lab l(stepped,91,0,100);auto plan=deepEtchPlan(DeepEtchStyle::Cyclic,DeepEtchPhase::Coat,{100,1,1,1});plan.profile.packetsPerStep=40;
    auto a=l.diagnostics();l.setControls(plan.controls);l.step(plan.profile);auto b=l.diagnostics();
    check(a.surfaceRange==1&&b.surfaceRange==0&&a.substrateRange==1&&b.substrateRange==1&&a.severitySum==b.severitySum,"film smooths outer range without smoothing substrate or removing damage");
    std::cout<<n<<" deep integration checks passed\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}


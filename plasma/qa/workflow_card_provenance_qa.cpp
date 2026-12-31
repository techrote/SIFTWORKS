// SPDX-License-Identifier: GPL-3.0-only
// Independent stage-card provenance QA. All observations are virtual game state.
#include "examples/workflow_experiments.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::examples;
namespace {
unsigned n=0;
void require(bool ok,const char* msg){++n;if(!ok)throw std::runtime_error(msg);}
std::string bytes(const Session&s){std::ostringstream out;s.save(out);return out.str();}
void expect(const Session&s,ExperimentChoice c,ExperimentStage e){
    auto b=bytes(s);require(experimentStage(s,c)==e,"card stage");
    require(bytes(s)==b,"card discovery mutates session");
}
Session reopen(const Session&s){std::istringstream in(bytes(s));bool legacy=true;auto r=Session::load(in,legacy);
    require(!legacy&&bytes(r)==bytes(s),"exact round trip");return r;}
}
int main(){
try{
    using S=ExperimentStage;
    Session a;a.sample(Sample::Mesa);
    ExperimentChoice card{Mode::CobraICP,Mode::PECVD};
    require(a.select(Mode::ReferenceEtch),"original preparation");
    for(int i=0;i<3;i++)a.step();
    require(a.lab().tick()==3&&a.lab().ledger().acceptedEtch>0,"actual original history");
    auto oldProfile=a.lab().history().front().profile;
    auto oldCells=a.lab().section();auto oldLedger=a.lab().ledger();
    expect(a,card,S::ReviewExisting);
    require(a.select(card.preparation),"select other preparation");
    require(!(a.profile()==oldProfile),"profile differs from historical source");
    require(a.lab().section()==oldCells&&a.lab().ledger()==oldLedger&&a.lab().tick()==3,"mode selection did not run");
    expect(a,card,S::Bookmark);
    auto reopened=reopen(a);expect(reopened,card,S::Bookmark);
    require(a.captureAfterEtch(),"bookmark actual retained history");
    require(a.afterEtch()->history().front().profile==oldProfile,"historical source retained, not relabelled");
    require(a.select(Mode::ICPCVD),"other coating");
    for(int i=0;i<3;i++)a.step();
    require(a.lab().ledger().emittedFilm>0,"actual other coating history");
    const auto before=a.lab().ledger();const auto tick=a.lab().tick();
    auto coatProfile=a.lab().history().back().profile;
    require(a.select(card.coating),"select card coating");
    require(!(a.profile()==coatProfile),"selected coating profile differs");
    require(a.lab().ledger()==before&&a.lab().tick()==tick,"no run in chosen coating");
    expect(a,card,S::ReviewExisting);
    auto r=reopen(a);expect(r,card,S::ReviewExisting);
    std::cout<<"mixed history: Bookmark and ReviewExisting are UI availability, not chosen-mode provenance.\n";
    Session z;z.sample(Sample::SealedMesa);
    ExperimentChoice zero{Mode::ReferenceEtch,Mode::ReferenceDeposit};
    require(z.select(zero.preparation),"zero preparation selection");
    require(z.knob(0,0),"off source");auto initial=z.lab().section();
    z.step();
    require(z.lab().tick()==1&&z.lab().ledger().acceptedEtch==0&&z.lab().ledger().emittedEtch==0&&z.lab().section()==initial,"zero-progress history");
    expect(z,zero,S::Bookmark);
    require(z.captureAfterEtch(),"zero-progress checkpoint allowed");
    expect(z,zero,S::ChooseCoating);
    require(z.select(zero.coating)&&z.knob(0,0),"off coating");
    z.step();expect(z,zero,S::ObserveCoverage);
    require(z.lab().ledger().emittedFilm==0&&z.lab().section()==initial,"still no material change");
    auto rz=reopen(z);expect(rz,zero,S::ObserveCoverage);
    std::cout<<"zero progress: Bookmark means permitted snapshot, not successful removal.\n";
    std::cout<<"Stage card independent provenance QA PASS "<<n<<" checks\n";
}catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}


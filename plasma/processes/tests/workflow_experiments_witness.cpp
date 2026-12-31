// SPDX-License-Identifier: GPL-3.0-only
#include "../../examples/workflow_experiments.hpp"
#include "../workflow_layouts.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::examples;
namespace {
unsigned checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Session reopen(const Session& s){
    std::istringstream in(bytes(s));bool legacy=true;auto r=Session::load(in,legacy);
    check(!legacy&&bytes(s)==bytes(r),"exact Session persistence");return r;
}
using Stage=ExperimentStage;
void at(const Session& s,ExperimentChoice c,Stage expected){
    auto before=bytes(s);check(experimentStage(s,c)==expected,"manual stage readiness");
    check(bytes(s)==before,"template never changes Session");
}
void run(Sample sample,ExperimentChoice choice,bool sealed){
    Session s;s.sample(sample);
    const auto initial=bytes(s);
    auto t=experimentTemplate(s.lab().reference());
    check(bool(t)&&t->sealed==sealed&&supportsChoice(*t,choice),"applicable editable template");
    auto copy=*t;copy.preparationChoices.clear();check(!supportsChoice(copy,choice),"editable descriptor copy");
    check(supportsChoice(*experimentTemplate(s.lab().reference()),choice),"catalogue not aliased");
    check(!supportsChoice(*t,{Mode::ALD,choice.coating})&&!supportsChoice(*t,{choice.preparation,Mode::BeamDeposit}),"unsupported mode pair refused");
    check(bytes(s)==initial,"discovery is read only");
    check(s.setRegions({{1,20},{28,57}}),"user edited independent regions");
    check(s.select(choice.preparation),"manual preparation selection");
    at(s,choice,Stage::ObserveRemoval);
    for(int i=0;i<10;i++)s.step();
    at(s,choice,Stage::Bookmark);
    auto resumed=reopen(s);at(resumed,choice,Stage::Bookmark);
    check(s.captureAfterEtch(),"manual bookmark succeeds");
    check(s.regions().size()==2&&s.regions()[0].begin==1&&s.regions()[1].begin==28,"custom gaps preserved");
    auto frozen=s.afterEtch()->section();
    at(s,choice,Stage::ChooseCoating);
    const auto prep=s.lab().ledger();
    check(sealed?prep.acceptedEtch==0:prep.acceptedEtch>0,"actual removal or sealed negative");
    check(s.select(choice.coating),"manual coating selection");
    at(s,choice,Stage::ObserveCoverage);
    check(s.knob(0,0),"source off control");auto still=s.lab().section();s.step();
    check(s.lab().section()==still&&s.lab().ledger()==prep,"inactive source cannot fabricate change");
    at(s,choice,Stage::ObserveCoverage);
    check(s.knob(0,70),"virtual source enabled in witness only");
    for(int i=0;i<6;++i)s.step();
    at(s,choice,Stage::ReviewExisting);
    check(s.afterEtch()->section()==frozen&&s.lab().ledger().acceptedEtch==prep.acceptedEtch,"checkpoint immutable");
    check(s.lab().balanced()&&s.lab().ledger().acceptedFilm>0,"actual film and finite ledger");
    auto rows=s.workflow();check(rows.size()==2,"custom gapped layout retained");
    if(sealed)for(auto& r:rows)for(auto& m:r.interfaces)for(auto& f:m)
        check(!f.exposed&&!f.coated,"sealed substrate no exposure");
    auto r=reopen(s);at(r,choice,Stage::ReviewExisting);
    check(r.regions()[0].begin==1&&r.regions()[1].begin==28,"manual windows survived");
    for(int i=0;i<3;++i){s.step();r.step();}
    check(bytes(r)==bytes(s),"exact continuation, no implicit replay/reset");
    std::cout<<unsigned(sample)<<" toy removed "<<prep.acceptedEtch<<" film "<<s.lab().ledger().acceptedFilm<<'\n';
}
}
int main(){try{
    run(Sample::Mesa,{Mode::CobraICP,Mode::PECVD},false);
    run(Sample::SealedMesa,{Mode::ReferenceEtch,Mode::ICPCVD},true);
    run(Sample::InP,{Mode::ReferenceEtch,Mode::ReferenceDeposit},false);
    run(Sample::SiCDamaged,{Mode::PolishOrdinary,Mode::PECVD},false);
    run(Sample::SiCClean,{Mode::PolishSelective,Mode::ICPCVD},false);
    run(Sample::SiCSealed,{Mode::PolishSelective,Mode::ReferenceDeposit},true);
    Session s;s.sample(Sample::Mesa);check(s.editMaskColumn(2),"custom mask revision");
    auto t=experimentTemplate(s.lab().reference());check(t&&t->family==ExperimentFamily::MaskedMesa,"edited mask recognized");
    auto fake=s.lab().reference();fake.cells[0]=Material::Film;check(!experimentTemplate(fake),"foreign geometry isn't classified by name");
    s.select(Mode::ReferenceDeposit);s.step();at(s,t->suggested,Stage::ReviewExisting);
    s.sample(Sample::Coating);check(!experimentTemplate(s.lab().reference()),"unrelated sample not suggested");
    at(s,t->suggested,Stage::Unavailable);
    std::cout<<"Virtual experiment templates PASS "<<checks<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

// SPDX-License-Identifier: GPL-3.0-only
#include "app/coating_observation.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void chk(bool x,const char* why){++checks;if(!x)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
std::string read(const Session& s){const auto b=bytes(s);const auto t=coatingObservationText(s);chk(bytes(s)==b,"read-only policy");return t;}
bool has(const std::string& t,const std::string& q){return t.find(q)!=std::string::npos;}
void run(Session& s,unsigned n){while(n--)s.step();}
}
int main(){try{
    Session none;none.sample(Sample::InP);chk(has(read(none),"Unavailable"),"unsupported geometry");
    Session s;s.sample(Sample::Coating);chk(s.select(Mode::ALD),"select");
    chk(s.setRegions({{0,24},{30,72}}),"custom gapped windows");
    auto t=read(s);chk(has(t,"ACTUAL committed history: none")&&has(t,"CURRENT selection: Cyclic ALD")&&has(t,"[0,24)")&&has(t,"[30,72)"),"empty history separate from current");
    s.step();t=read(s);chk(has(t,"Pending next phase:")&&has(t,"not credited as committed")&&has(t,"Ray entries / completed cycles: 0 / 0"),"pending not committed");
    run(s,3);t=read(s);chk(has(t,"ACTUAL committed history: completed surface cycles")&&has(t,"Ray entries / completed cycles: 0 / 1")&&has(t,"No pending phase."),"committed");
    chk(s.select(Mode::ReferenceDeposit),"mode change");t=read(s);
    chk(has(t,"ACTUAL committed history: completed surface cycles")&&has(t,"CURRENT selection: Reference film"),"selection not historical identity");
    s.step();t=read(s);chk(has(t,"mixed ray film and completed surface cycles"),"mixed");
    const auto b=bytes(s);std::istringstream in(b);bool legacy=true;auto reopened=Session::load(in,legacy);
    chk(!legacy&&bytes(reopened)==b&&read(reopened)==t,"exact reopen including view");
    Session rays;rays.sample(Sample::Coating);chk(rays.select(Mode::PECVD),"ray selection");rays.step();chk(has(read(rays),"ACTUAL committed history: ray film"),"ray provenance");
    Session open,closed;open.sample(Sample::SealedMesa);closed.sample(Sample::SealedMesa);
    chk(open.editMaskColumn(24),"opened one column");
    chk(open.select(Mode::ALD)&&closed.select(Mode::ALD),"matched choice");run(open,8);run(closed,8);
    const auto a=read(open),z=read(closed);
    chk(has(a,"coated/exposed 1/1 0/0 0/0")&&!has(z,"coated/exposed 1/1"),"opened substrate face");
    chk(has(z,"coated/exposed 0/0 0/0 0/0")&&closed.lab().ledger().acceptedFilm>0,"sealed film does not imply substrate coverage");
    chk(open.lab().ledger().emittedFilm==closed.lab().ledger().emittedFilm,"matched issuance");
    Session wrong;wrong.sample(Sample::Coating);chk(wrong.select(Mode::ReferenceEtch),"etch selection");wrong.step();
    chk(has(read(wrong),"inapplicable")&&!has(read(wrong),"Current measurement windows"),"refuse wrong history");
    std::cout<<"Virtual coating presentation PASS "<<checks<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

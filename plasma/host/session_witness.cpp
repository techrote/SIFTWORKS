// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include <iostream>
#include <sstream>
using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<"\n";}
std::string save(const Session& s){std::ostringstream out;s.save(out);return out.str();}
std::string raw(const Lab& l){std::ostringstream out;l.save(out);return out.str();}
bool rejectRaw(std::string s){try{std::istringstream in(s);(void)Lab::load(in);return false;}catch(...){return true;}}
void run(Session& s,unsigned n){for(unsigned i=0;i<n;i++)s.step();}
}
int main()try{
    Session s;
    check(s.mode()==Mode::CobraICP&&s.lab().reference().count()[6]>0&&s.lab().reference().count()[5]>0,"default shared layered specimen and ICP mode");
    check(s.knob(0,60)&&s.knob(1,100)&&s.knob(2,0),"independent ICP controls");
    auto a=s.profile();check(s.knob(0,90)&&s.profile()==a,"ICP supply changes only emitted gate");
    s.knob(0,60);run(s,30);
    const auto before=s.lab().section();const auto removed=s.lab().ledger().acceptedEtch;
    check(removed>0&&s.lab().balanced()&&s.lab().ledger().emittedEtch==3240,"native session uses actual Stage B ICP profile");
    Session rie,pe;rie.select(Mode::CapacitiveRIE);pe.select(Mode::CapacitivePE);
    check(!rie.knob(1,99)&&!pe.knob(1,99)&&rie.effectiveControls().bias==rie.knobs().source&&pe.effectiveControls().bias==0,"capacitive independent bias cannot be changed");
    rie.knob(0,60);pe.knob(0,60);run(rie,30);run(pe,30);
    check(rie.lab().ledger().emittedEtch==3240&&pe.lab().ledger().emittedEtch==3240&&rie.lab().section()!=pe.lab().section(),"same source stock, distinct real RIE/PE geometry");
    std::cout<<"SESSION ICP="<<removed<<" RIE="<<rie.lab().ledger().acceptedEtch<<" PE="<<pe.lab().ledger().acceptedEtch<<"\n";
    s.select(Mode::CapacitivePE);
    check(s.lab().section()==before&&s.lab().ledger().acceptedEtch==removed,"switch tool does not reset accumulated geometry or stocks");
    s.step();s.select(Mode::ReferenceDeposit);run(s,8);
    check(s.lab().balanced()&&s.lab().ledger().acceptedFilm>0&&s.lab().section()!=before,"generic film deposits on previous named-process geometry");
    std::string saved=save(s);std::istringstream stream(saved);bool legacy=true;auto loaded=Session::load(stream,legacy);
    check(!legacy&&save(loaded)==saved,"exact session roundtrip retains mode and all settings");
    loaded.select(Mode::CobraICP);s.select(Mode::CobraICP);
    check(s.knobs()==Knobs{60,100,0}&&save(loaded)==save(s),"independent prior mode settings persisted across deposit and reopen");
    loaded.step();s.step();check(save(loaded)==save(s),"restored next named-process step exactly deterministic");
    auto corrupt=saved;auto pos=corrupt.find("SIFT_PLASMA_SESSION 1\n4\n");check(pos==0,"wrapper fixture recognized");
    corrupt[pos+22]='9';bool invalid=false;try{std::istringstream bad(corrupt);(void)Session::load(bad,legacy);}catch(...){invalid=true;}
    check(invalid,"bad wrapper rejected");
    Lab rawLab;rawLab.step();std::istringstream old(raw(rawLab));auto oldSession=Session::load(old,legacy);
    check(legacy&&oldSession.mode()==Mode::ReferenceEtch&&raw(oldSession.lab())==raw(rawLab),"legacy v1 snapshot preserved; explicit reference selection");
    Session closed;closed.sample(Sample::SealedMesa);run(closed,15);
    check(closed.lab().ledger().acceptedEtch==0&&closed.lab().section()==closed.lab().reference(),"sealed actual source control");
    Session editable;auto maskCount=editable.lab().reference().count()[2];check(editable.editMaskColumn(0)&&editable.lab().reference().count()[2]==maskCount-1,"operator mask edit creates actual fresh reference");
    editable.step();check(!editable.editMaskColumn(0),"mask edit cannot overwrite a running history");

    // Same-count relocation is not justified by zero accepted history.
    Section tiny{1,4,"zero-history relocation",{Material::Empty,Material::InP,Material::GaN,Material::SiC}};
    Lab l(tiny,19,4,4);auto tamper=[&](const Lab& x){
        std::string q=raw(x);std::string original="1 4 \"zero-history relocation\"\n0\n1\n5\n4\n";
        auto at=q.find(original);check(at!=std::string::npos,"v1 integrity fixture");
        at=q.find(original,at+original.size());check(at!=std::string::npos,"v1 live fixture");
        q.replace(at,original.size(),"1 4 \"zero-history relocation\"\n0\n5\n1\n4\n");return q;};
    check(rejectRaw(tamper(l)),"zero-history equal-inventory relocation rejected");
    auto c=l.controls();c.source=0;l.setControls(c);l.step();
    check(rejectRaw(tamper(l)),"all-zero accepted history equal-inventory relocation rejected");
    std::cout<<"Stage B session / integrity witness complete\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}

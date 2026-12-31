// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
void check(bool ok,const char* label){if(!ok)throw std::runtime_error(label);std::cout<<"PASS "<<label<<'\n';}
template<class T> std::string save(const T& x){std::ostringstream out;x.save(out);return out.str();}
Session load(const std::string& bytes,bool& legacy){std::istringstream in(bytes);return Session::load(in,legacy);}
bool rejects(const std::string& bytes){try{bool legacy=false;(void)load(bytes,legacy);return false;}catch(const std::exception&){return true;}}
SourceProfile explicitProfile(unsigned fraction,unsigned direct,unsigned neutral,
                             std::array<unsigned,material_count> yields){
    SourceProfile p;p.packetsPerStep=180;p.directFraction=fraction;p.directSpread=direct;
    p.neutralSpread=neutral;p.tilt=0;p.etchYield=yields;p.depositYield=0;return p;
}
void compareStep(Session& s,Lab& independent,Controls c,SourceProfile p,unsigned n){
    if(!independent.setControls(c))throw std::runtime_error("oracle control");
    const auto actual=s.step(),expected=independent.step(p);
    check(actual.emitted==n&&expected.emitted==n&&s.lab().history().back().profile==p&&
          s.lab().history().back().controls==c&&save(s.lab())==save(independent),
          "named session step matches literal independently prescribed profile and entire Lab state");
}
}
int main()try{
    Session session;
    Lab oracle(session.lab().reference());
    const auto icp=explicitProfile(100,0,65,{0,80,0,40,38,82,43,65});
    const auto pe=explicitProfile(5,75,94,{0,44,0,20,18,46,16,42});
    const auto rie=explicitProfile(52,18,75,{0,53,0,25,23,55,23,48});
    const Controls ic{Operation::Etch,50,100,0},pc{Operation::Etch,40,0,60},rc{Operation::Etch,50,50,0};
    session.knob(0,50);session.knob(1,100);session.knob(2,0);
    compareStep(session,oracle,ic,icp,90);
    session.select(Mode::CapacitiveRIE);session.knob(0,50);session.knob(2,0);
    compareStep(session,oracle,rc,rie,90);
    session.select(Mode::CapacitivePE);session.knob(0,40);session.knob(2,60);
    oracle.setControls(pc);
    check(save(session.lab())==save(oracle)&&session.profile()==pe&&session.lab().tick()==2,
          "pending PE checkpoint has not executed its newly selected mode");
    const auto pending=save(session);
    bool legacy=true;auto restored=load(pending,legacy);
    check(!legacy&&restored.mode()==Mode::CapacitivePE&&restored.knobs()==Knobs{40,75,60}&&
          restored.effectiveControls()==pc&&restored.profile()==pe&&save(restored)==pending,
          "reopened pending PE uses its own mode and knobs, not the last executed RIE");
    compareStep(restored,oracle,pc,pe,72);
    session.step();
    check(save(session)==save(restored),"unchanged next PE action and retained history after reopening");
    restored.select(Mode::CobraICP);oracle.setControls(ic);
    check(restored.knobs()==Knobs{50,100,0}&&save(restored.lab())==save(oracle),
          "return to ICP restores independent settings without dropping PE history");
    compareStep(restored,oracle,ic,icp,90);
    restored.select(Mode::CapacitiveRIE);
    check(restored.knobs()==Knobs{50,75,0}&&restored.profile()==rie,
          "return to RIE restores its own dispersion and drive independently of PE");
    compareStep(restored,oracle,rc,rie,90);
    auto mismatched=pending;
    // Modify current PE source while embedded Lab effective controls remain original.
    const std::string before="40 75 60\n";
    auto at=mismatched.find(before);
    check(at!=std::string::npos,"pending wrapper fixture found");
    mismatched.replace(at,before.size(),"41 75 60\n");
    check(rejects(mismatched),"valid-range wrapper knob mismatch cannot silently change resumed mode");
    const Controls film{Operation::Deposit,100,80,10};oracle.setControls(film);
    oracle.step();
    const auto raw=save(oracle);
    const auto old=load(raw,legacy);
    check(legacy&&old.mode()==Mode::ReferenceDeposit&&old.knobs()==Knobs{100,80,10}&&
          old.lab().ledger().acceptedFilm>0&&save(old.lab())==raw,
          "legacy deposit state imports into reference deposit, with film and earlier named etch history intact");
    auto next=load(raw,legacy);oracle.step();next.step();
    check(save(next.lab())==save(oracle),"legacy resumed deposition matches uninterrupted specimen and RNG");
    // Independent RNG tamper control: no emitted packet can justify RNG change.
    Lab pristine; auto zero=pristine.controls();zero.source=0;pristine.setControls(zero);pristine.step();
    auto damaged=save(pristine);const std::string seeds="20261230 20261230 ";
    at=damaged.find(seeds);
    check(at!=std::string::npos,"legacy unchanged RNG fixture found");
    damaged.replace(at,seeds.size(),"20261230 20261231 ");
    check(rejects(damaged),"zero-emission history with altered RNG rejected through legacy Session loader");
    std::cout<<"Named pending-mode and legacy resume qualification complete\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}

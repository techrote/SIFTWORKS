// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include <iostream>
#include <string>
#include <stdexcept>
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string saved(const Session& s){std::ostringstream out;s.save(out);return out.str();}
void has(const std::string& text,const std::string& fragment){check(text.find(fragment)!=std::string::npos,fragment.c_str());}
void inspect(const Session& s){
    const auto before=saved(s),report=s.sequencePassport();
    check(saved(s)==before,"inspection mutated saved bytes");
    bool legacy=true;std::istringstream in(before);auto restored=Session::load(in,legacy);
    check(!legacy&&saved(restored)==before,"reopen exact bytes");
    check(restored.sequencePassport()==report,"reopen exact passport");
}
}
int main(){
    Session s;inspect(s);has(s.sequencePassport(),"No authored");
    check(s.authorSequence({{Mode::ReferenceEtch,41,9,12},{Mode::ReferenceDeposit,63,17,13}}),"author");
    inspect(s);has(s.sequencePassport(),"Preparation: Reference etch | Paused");
    has(s.sequencePassport(),"Coating: Reference film | Waiting for checkpoint");
    check(s.resumeSequence(),"resume");inspect(s);
    for(unsigned i=0;i<30&&s.sequenceProgress().state==SequenceState::Ready;++i){
        s.step();inspect(s);
        if(s.sequenceProgress().state==SequenceState::Ready){
            check(s.pauseSequence(),"pause mid-work");inspect(s);
            has(s.sequencePassport(),"Paused");check(s.resumeSequence(),"resume mid-work");
        }
        if(s.afterEtch()){
            has(s.sequencePassport(),"Complete (retained)");
            has(s.sequencePassport(),"Retained preparation picture: tick "+std::to_string(s.afterEtch()->tick()));
        }
    }
    check(s.sequenceProgress().state==SequenceState::Complete,"both stages complete");
    const auto final=s.sequencePassport();
    has(final,"Coating: Reference film | Complete");
    has(final,"Committed cells "+std::to_string(s.lab().ledger().acceptedFilm)+" / 17");
    check(s.clearSequence(),"clear complete");has(s.sequencePassport(),"No authored");
    check(s.lab().tick()>0&&s.afterEtch(),"clear retained worked specimen");
    s.reset();inspect(s);check(!s.afterEtch()&&!s.lab().tick(),"reset");
    Session off;check(off.authorSequence({{Mode::ReferenceEtch,0,9,12},{Mode::ReferenceDeposit,63,17,13}}),"author off");
    inspect(off);has(off.sequencePassport(),"Blocked: virtual source off");check(!off.resumeSequence(),"blocked cannot run");
    Session limit;check(limit.authorSequence({{Mode::ReferenceEtch,1,10000,1},{Mode::ReferenceDeposit,63,17,13}}),"author limit");
    check(limit.resumeSequence(),"resume limit");limit.step();inspect(limit);
    has(limit.sequencePassport(),"Blocked: turn allowance used");
    Session waiting;check(waiting.authorSequence({{Mode::ReferenceEtch,41,9,12},{Mode::ReferenceDeposit,0,17,13}}),"author off coating");
    check(waiting.resumeSequence(),"resume prep");
    for(unsigned i=0;i<12&&waiting.sequenceProgress().state==SequenceState::Ready;++i)waiting.step();
    inspect(waiting);check(waiting.afterEtch()!=nullptr,"retained prep");
    has(waiting.sequencePassport(),"Coating: Reference film | Blocked");has(waiting.sequencePassport(),"Blocked: virtual source off");
    std::cout<<"Sequence passport: "<<checks<<" assertions passed\n";
}

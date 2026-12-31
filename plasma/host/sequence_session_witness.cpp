// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include <iostream>
#include <sstream>
using namespace sift::plasma;
using namespace sift::plasma::app;
unsigned checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream out;s.save(out);return out.str();}
Session reopened(const Session& s){bool legacy=true;std::istringstream in(bytes(s));auto copy=Session::load(in,legacy);check(!legacy&&bytes(copy)==bytes(s),"exact sequence save");return copy;}
int main(){try{
    // Arbitrary tutorial grid counts, not actual operating parameters.
    SequencePlan p{{Mode::ReferenceEtch,70,80,20},{Mode::ReferenceDeposit,70,100,20}};
    Session s;s.sample(Sample::Mesa);
    auto wrong=p;wrong.coating.mode=Mode::ALD;
    auto before=bytes(s);
    check(!s.authorSequence(wrong)&&bytes(s)==before,"incompatible plan no mutation");
    check(s.authorSequence(p)&&s.sequenceProgress().state==SequenceState::Paused,"author pauses");
    auto paused=bytes(s);s.step();check(bytes(s)==paused,"paused step inert");
    check(!s.select(Mode::CapacitivePE)&&!s.knob(0,1)&&!s.setField(std::nullopt)&&!s.captureAfterEtch()&&!s.editMaskColumn(0),"manual state mutation locked");
    check(bytes(s)==paused,"refusal exact");
    auto copy=reopened(s);
    check(s.resumeSequence()&&copy.resumeSequence(),"resume");
    check(!s.clearSequence(),"live clear refusal");
    s.step();copy.step();
    check(bytes(copy)==bytes(s),"preparation continuation exact");
    s.pauseSequence();copy.pauseSequence();auto before2=bytes(s);s.step();check(bytes(s)==before2,"pause mid prep");
    copy=reopened(copy);s.resumeSequence();copy.resumeSequence();
    for(unsigned i=0;i<20&&s.sequenceProgress().stage==0;++i){
        s.step();copy.step();check(bytes(copy)==bytes(s),"step parity");
    }
    check(s.afterEtch()&&s.sequenceProgress().stage==1&&s.mode()==p.coating.mode,"real checkpoint transition");
    check(s.afterEtch()->ledger().acceptedEtch>=p.preparation.goal&&!s.lab().ledger().acceptedFilm,"no same-turn coating");
    check(s.afterEtch()->section()==s.lab().section(),"freeze actual endpoint");
    const auto checkpoint=s.afterEtch()->section();
    // Simulate a persisted interruption at the accepted threshold before the
    // bookmark was allocated, using the actual already-executed prep Lab body
    // and the authentic fresh program header (not fabricated accepted counts).
    auto bodyOffset=paused.find("SIFT_PLASMA ");
    check(bodyOffset!=std::string::npos,"sequence body offset");
    std::ostringstream body;s.afterEtch()->save(body);
    std::istringstream pendingInput(paused.substr(0,bodyOffset)+body.str());
    bool isLegacy=false;auto pending=Session::load(pendingInput,isLegacy);
    check(!isLegacy&&pending.sequenceProgress().stage==0&&!pending.afterEtch()&&pending.resumeSequence(),"recover pending bookmark");
    const auto atTick=pending.lab().tick();auto boundary=pending.step();
    check(!boundary.emitted&&pending.lab().tick()==atTick&&bytes(pending)==bytes(s),"bookmark retry consumes no extra turn");
    auto transition=reopened(s);
    check(transition.sequenceProgress().stage==1,"transition reopen");
    s.step();transition.step();
    check(bytes(s)==bytes(transition),"first coating same after reopen");
    s.pauseSequence();auto midpoint=reopened(s);
    check(midpoint.resumeSequence()&&s.resumeSequence(),"mid coating resume");
    for(unsigned i=0;i<20&&s.sequenceProgress().state==SequenceState::Ready;++i){s.step();midpoint.step();}
    check(s.sequenceProgress().state==SequenceState::Complete&&s.lab().balanced(),"actual complete");
    check(s.afterEtch()->section()==checkpoint&&s.lab().ledger().acceptedFilm>=p.coating.goal,"actual film and immutable prep");
    check(bytes(s)==bytes(midpoint),"completion exact");
    auto done=bytes(s);auto completed=reopened(s);
    check(!completed.resumeSequence(),"completed resume refused");completed.step();
    check(bytes(completed)==done,"no duplicate operation");
    check(completed.clearSequence()&&completed.afterEtch(),"clear retains checkpoint");
    check(!completed.authorSequence(p),"nonfresh author refused");
    auto tamper=done;auto marker=tamper.find("\n0 70 80 20\n4 70 100 20\n");
    // Header marker uses stable virtual mode IDs 0 and 4.
    check(marker!=std::string::npos,"serialized recipe marker");
    tamper.replace(marker,std::string("\n0 70 80 20\n4 70 100 20\n").size(),"\n0 71 80 20\n4 70 100 20\n");
    bool rejected=false;try{std::istringstream f(tamper);bool old=false;(void)Session::load(f,old);}catch(...){rejected=true;}
    check(rejected,"tampered source refused");
    Session sealed;sealed.sample(Sample::SealedMesa);
    SequencePlan limit{{Mode::ReferenceEtch,70,100,2},{Mode::ReferenceDeposit,70,10,10}};
    check(sealed.authorSequence(limit)&&sealed.resumeSequence(),"sealed negative author");
    sealed.step();sealed.step();auto noMore=bytes(sealed);sealed.step();
    check(sealed.sequenceProgress().state==SequenceState::Blocked&&!sealed.afterEtch()&&bytes(sealed)==noMore,"limit/no changed cells cannot complete");
    auto blocked=reopened(sealed);check(!blocked.resumeSequence(),"terminal blocked reopen");
    Session dark;auto zero=p;zero.preparation.source=0;check(dark.authorSequence(zero),"zero source control author");auto darkBytes=bytes(dark);dark.step();
    check(dark.sequenceProgress().state==SequenceState::Blocked&&dark.lab().tick()==0&&bytes(dark)==darkBytes,"dark source no mutation");
    auto old=Session{};auto oldCopy=reopened(old);check(!oldCopy.sequence(),"legacy no program");
    // Named ordinary virtual mode path also validates its real profile.
    Session namedSession;namedSession.sample(Sample::Mesa);
    SequencePlan namedPlan{{Mode::CobraICP,70,80,20},{Mode::PECVD,70,100,20}};
    check(namedSession.authorSequence(namedPlan)&&namedSession.resumeSequence(),"named virtual sequence");
    for(unsigned i=0;i<40&&namedSession.sequenceProgress().state==SequenceState::Ready;++i)namedSession.step();
    check(namedSession.sequenceProgress().state==SequenceState::Complete,"named completed");
    (void)reopened(namedSession);
    // Valid active-field sequence shares the existing canonical profile.
    Session field;field.sample(Sample::Mesa);
    processes::FieldSpec disk;disk.family=processes::FieldFamily::DirectedSpot;disk.sourceX=5;
    check(field.setField(disk)&&field.authorSequence(namedPlan)&&field.resumeSequence(),"field plan");
    for(unsigned i=0;i<40&&field.sequenceProgress().state==SequenceState::Ready;++i)field.step();
    check(field.sequenceProgress().state==SequenceState::Complete&&field.lab().balanced(),"field plan completed");
    (void)reopened(field);
    // Coating with no emission remains blocked at a real immutable removal bookmark.
    Session noFilm;noFilm.sample(Sample::Mesa);auto silent=p;silent.coating.source=0;
    check(noFilm.authorSequence(silent)&&noFilm.resumeSequence(),"coating zero-source plan");
    for(unsigned i=0;i<20&&noFilm.sequenceProgress().state==SequenceState::Ready;++i)noFilm.step();
    auto frozen=noFilm.afterEtch();check(frozen&&noFilm.sequenceProgress().state==SequenceState::Blocked&&!noFilm.lab().ledger().acceptedFilm,"no phantom coating");
    auto still=reopened(noFilm);auto frozenBytes=bytes(still);still.step();check(bytes(still)==frozenBytes,"blocked coating no duplicate");
    std::cout<<"Virtual sequence PASS: "<<checks<<" checks, accepted "<<s.lab().ledger().acceptedEtch<<"/"<<s.lab().ledger().acceptedFilm<<", steps "<<s.lab().tick()<<"\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}

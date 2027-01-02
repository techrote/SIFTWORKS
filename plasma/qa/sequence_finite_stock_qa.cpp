// SPDX-License-Identifier: GPL-3.0-only
// Fictional drawing-cell sequence QA. No real equipment or recipe settings.
#include "../app/session.hpp"
#include "../examples/layer_gallery.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::examples;

namespace {
unsigned checks=0;
void require(bool condition,const char* what){
    ++checks;if(!condition)throw std::runtime_error(what);
}
template<class T> std::string snapshot(const T& t){
    std::ostringstream out;t.save(out);return out.str();
}
Session imported(const Lab& raw){
    std::istringstream in(snapshot(raw));bool legacy=false;
    auto s=Session::load(in,legacy);require(legacy,"raw finite toy fixture imported");
    require(snapshot(s.lab())==snapshot(raw),"exact raw fixture retained");
    require(s.setRegions(galleryWindows()),"actual authored partition");
    return s;
}
Session reopen(const Session& s){
    const auto bytes=snapshot(s);std::istringstream in(bytes);bool legacy=true;
    auto copy=Session::load(in,legacy);
    require(!legacy&&snapshot(copy)==bytes,"exact wrapper reopen");return copy;
}
bool sameDelta(const Delta& a,const Delta& b){
    return a.emitted==b.emitted&&a.etched==b.etched&&a.deposited==b.deposited&&
           a.escaped==b.escaped&&a.blocked==b.blocked&&a.rejected==b.rejected;
}
void inert(Session& s){
    auto bytes=snapshot(s);
    const auto d=s.step();
    require(!d.emitted&&!d.etched&&!d.deposited&&snapshot(s)==bytes,
            "terminal/paused call is byte-identically inert");
}
void compareCensus(const Lab& lab,const Section& before,const Section& after,
                   const Delta& d,Operation op){
    unsigned changed=0;
    for(std::size_t i=0;i<before.cells.size();++i){
        if(before.cells[i]==after.cells[i])continue;
        // The independent coordinate census distinguishes actual changes from
        // a progress counter or a nominal source/supply setting.
        require(op==Operation::Etch
                ? before.cells[i]!=Material::Empty&&before.cells[i]!=Material::Mask&&after.cells[i]==Material::Empty
                : before.cells[i]==Material::Empty&&after.cells[i]==Material::Film,
                "only the intended material transition");
        ++changed;
    }
    require(changed==(op==Operation::Etch?d.etched:d.deposited),"grid census matches delta");
    require(d.emitted==d.etched+d.deposited+d.escaped+d.blocked+d.rejected,
            "independent turn accounting");
    require(lab.balanced(),"actual finite stock is balanced");
}

void exercise(const GalleryDrawing& drawing,unsigned seed){
    const auto grid=layerGallery(drawing);
    const Controls etch{Operation::Etch,70,75,20},film{Operation::Deposit,70,75,20};
    // Use one actual manual turn to determine a *test* fixture's finite stock
    // and integer work goal. The independent reference below bypasses Session's
    // sequence state and checkpoint/goal logic, and executes the same cell law.
    Lab probe(grid,seed);
    require(probe.setControls(etch),"probe initial operation");
    const auto first=probe.step();
    const auto prepared=probe.section();
    require(first.emitted&&first.etched,"nontrivial actual first turn");
    compareCensus(probe,grid,prepared,first,Operation::Etch);
    require(probe.setControls(film),"probe second operation");
    const auto second=probe.step();
    require(second.emitted&&second.deposited,"nontrivial actual second turn");
    compareCensus(probe,prepared,probe.section(),second,Operation::Deposit);

    Lab direct(grid,seed,first.emitted,second.emitted);
    require(direct.setControls(etch),"finite reference setup");
    auto initial=snapshot(direct);
    auto a=direct.step();const auto exactPrep=snapshot(direct);
    require(sameDelta(a,first)&&!direct.etchRemaining(),"prep exhausts exact stock");
    require(direct.setControls(film),"manual reference film selection");
    const auto startFilm=snapshot(direct);
    auto b=direct.step();const auto exactDone=snapshot(direct);
    require(sameDelta(b,second)&&!direct.filmRemaining(),"film exhausts exact stock");

    SequencePlan plan{{Mode::ReferenceEtch,etch.source,unsigned(a.etched),1},
                      {Mode::ReferenceDeposit,film.source,unsigned(b.deposited),1}};
    auto fresh=[&](std::uint64_t es,std::uint64_t fs){
        Lab l(grid,seed,es,fs);require(l.setControls(etch),"raw source");
        return imported(l);
    };
    auto start=[&](Session& s,const SequencePlan& p){
        require(s.authorSequence(p)&&s.sequenceProgress().state==SequenceState::Paused,"valid plan authored");
        inert(s);require(s.resumeSequence(),"explicitly resumed");
    };
    // Positive: both goals, turn limits and stocks meet at the same boundary.
    auto exact=fresh(first.emitted,second.emitted);
    const auto unplanned=snapshot(exact);
    auto reject=[&](SequencePlan invalid){
        require(!exact.authorSequence(invalid)&&snapshot(exact)==unplanned,"invalid plan is atomic");
    };
    auto invalid=plan;invalid.preparation.source=101;reject(invalid);
    invalid=plan;invalid.preparation.goal=0;reject(invalid);
    invalid=plan;invalid.coating.goal=10001;reject(invalid);
    invalid=plan;invalid.coating.turnLimit=0;reject(invalid);
    invalid=plan;invalid.preparation.turnLimit=1001;reject(invalid);
    require(snapshot(exact.lab())==initial,"same finite initial Lab");
    start(exact,plan);
    auto p0=reopen(exact);
    require(p0.sequenceProgress().state==SequenceState::Ready,"running state roundtrip");
    require(sameDelta(exact.step(),a)&&sameDelta(p0.step(),a),"exact manual prep delta");
    require(snapshot(exact)==snapshot(p0),"saved initial run real parity");
    require(exact.sequenceProgress().stage==1&&exact.sequenceProgress().turns==0&&
            exact.sequenceProgress().accepted==0&&exact.sequenceProgress().state==SequenceState::Ready,
            "first goal wins even on final prep turn/stock");
    require(exact.afterEtch()&&snapshot(*exact.afterEtch())==exactPrep&&snapshot(exact.lab())==startFilm,
            "frozen exact raw boundary; coating not yet emitted");
    require(!exact.clearSequence(),"running plan cannot be silently cleared");
    auto mid=reopen(exact);
    require(sameDelta(exact.step(),b)&&sameDelta(mid.step(),b),"exact manual coating delta");
    require(exact.sequenceProgress().state==SequenceState::Complete&&
            exact.sequenceProgress().turns==1&&exact.sequenceProgress().accepted==b.deposited,
            "completion wins even on final coating turn/stock");
    require(snapshot(exact)==snapshot(mid)&&snapshot(exact.lab())==exactDone&&
            snapshot(*exact.afterEtch())==exactPrep,"exact final Lab and immutable bookmark");
    require(exact.lab().tick()==2&&exact.lab().history().size()==2,"exact two physical turns");
    auto done=reopen(exact);inert(done);
    require(!done.resumeSequence(),"terminal completion cannot resume");

    // Matched negatives differ only by a single unreachable accepted cell.
    auto shortPrep=fresh(first.emitted,second.emitted);
    auto p=plan;++p.preparation.goal;start(shortPrep,p);
    require(sameDelta(shortPrep.step(),a),"same physical prep as complete control");
    require(shortPrep.sequenceProgress().state==SequenceState::Blocked&&!shortPrep.afterEtch()&&
            snapshot(shortPrep.lab())==exactPrep,"goal miss by one cannot invent checkpoint");
    auto failedPrep=reopen(shortPrep);inert(failedPrep);
    require(!failedPrep.resumeSequence(),"blocked prep cannot resume");

    auto shortFilm=fresh(first.emitted,second.emitted);
    p=plan;++p.coating.goal;start(shortFilm,p);
    require(sameDelta(shortFilm.step(),a)&&sameDelta(shortFilm.step(),b),"same two physical deltas");
    require(shortFilm.sequenceProgress().state==SequenceState::Blocked&&shortFilm.afterEtch()&&
            snapshot(shortFilm.lab())==exactDone&&snapshot(*shortFilm.afterEtch())==exactPrep,
            "goal miss by one cannot invent completion or destroy bookmark");
    auto failedFilm=reopen(shortFilm);inert(failedFilm);
    require(!failedFilm.resumeSequence(),"blocked coating cannot resume");

    // Explicit pause and cancel keep committed material state. Continuing via
    // the normal manual mode must still emit precisely the one unperformed turn.
    auto cancel=fresh(first.emitted,second.emitted);start(cancel,plan);
    require(sameDelta(cancel.step(),a)&&cancel.pauseSequence(),"pause at achieved boundary");
    auto paused=reopen(cancel);inert(paused);
    require(paused.clearSequence()&&!paused.sequence()&&
            snapshot(paused.lab())==startFilm&&snapshot(*paused.afterEtch())==exactPrep,
            "cancel keeps real post-preparation state");
    require(!paused.resumeSequence()&&!paused.authorSequence(plan),"cannot restart over retained work");
    require(sameDelta(paused.step(),b)&&snapshot(paused.lab())==exactDone&&
            snapshot(*paused.afterEtch())==exactPrep,"manual continuation executes missing turn exactly");
    auto canceled=reopen(paused);require(!canceled.sequence()&&canceled.afterEtch(),"cancel persists without plan");

    auto zeroPrep=fresh(0,second.emitted);
    require(zeroPrep.authorSequence(plan)&&zeroPrep.sequenceProgress().state==SequenceState::Blocked&&
            !zeroPrep.resumeSequence()&&!zeroPrep.afterEtch(),"empty initial stock blocks before any turn");
    inert(zeroPrep);
    auto zeroFilm=fresh(first.emitted,0);start(zeroFilm,plan);
    require(sameDelta(zeroFilm.step(),a)&&zeroFilm.sequenceProgress().state==SequenceState::Blocked&&
            zeroFilm.afterEtch()&&zeroFilm.lab().tick()==1&&!zeroFilm.lab().ledger().emittedFilm,
            "empty coating stock blocks at authentic boundary");
    auto noFilm=reopen(zeroFilm);inert(noFilm);
    require(!noFilm.resumeSequence(),"empty coating stock cannot resume");
    std::cout<<"seed "<<seed<<" actual prep "<<a.etched<<'/'<<a.emitted
             <<" film "<<b.deposited<<'/'<<b.emitted<<" | finite two-turn and cancel/refusal arms\n";
}
}
int main(){
    try{
        auto edited=GalleryDrawing{};
        edited.left.halfWidth=9;edited.left.shallow=2;edited.left.extra=5;edited.right.open=false;
        exercise(edited,117);
        exercise(GalleryDrawing{},927);
        std::cout<<"Virtual finite-sequence QA PASS "<<checks<<" checks\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}

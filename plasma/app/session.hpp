// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "model/lab.hpp"
#include "processes/etch_modes.hpp"
#include "examples/mesa_fixture.hpp"
#include "processes/ppde.hpp"
#include "examples/sic_fixture.hpp"
#include "processes/drie.hpp"
#include "examples/silicon_trench.hpp"
#include "examples/coating_fixture.hpp"
#include "app/surface_transaction.hpp"
#include "app/field_setup.hpp"
#include "examples/nanogrowth_fixture.hpp"
#include "examples/beam_fixture.hpp"
#include "examples/layer_gallery.hpp"
#include "app/picture_operations.hpp"
#include "processes/beam_exchange.hpp"
#include "processes/workflow_readout.hpp"
#include <iomanip>
#include <array>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace sift::plasma::app {
enum class Mode : unsigned { ReferenceEtch, CobraICP, CapacitiveRIE, CapacitivePE, ReferenceDeposit, PolishOrdinary, PolishSelective, CyclicDRIE, UnprotectedDRIE, SmoothDRIE, PECVD, ICPCVD, ALD, NanoCVD, BeamEtch, BeamDeposit, Count };
enum class Sample : unsigned { InP, Mesa, SealedMesa, SiCDamaged, SiCClean, SiCSealed, Trench, SealedTrench, Coating, Nano, NanoUnseeded, Beam };
constexpr unsigned modeCount=static_cast<unsigned>(Mode::Count), legacyModeCount=5, damageModeCount=7, deepModeCount=10, depositionModeCount=13, nanoModeCount=14;
constexpr unsigned id(Mode m) {return static_cast<unsigned>(m);}
struct Knobs {unsigned source=70,bias=75,spread=20; bool operator==(const Knobs&) const=default;};
inline bool beamMode(Mode m){return m==Mode::BeamEtch||m==Mode::BeamDeposit;}
inline bool named(Mode m){return m==Mode::CobraICP||m==Mode::CapacitiveRIE||m==Mode::CapacitivePE;}
inline bool polishMode(Mode m){return m==Mode::PolishOrdinary||m==Mode::PolishSelective;}
inline bool deepMode(Mode m){return m==Mode::CyclicDRIE||m==Mode::UnprotectedDRIE||m==Mode::SmoothDRIE;}
inline processes::DeepEtchStyle deepStyle(Mode m){if(!deepMode(m))throw std::invalid_argument("not a deep etch mode");return static_cast<processes::DeepEtchStyle>(id(m)-id(Mode::CyclicDRIE));}
inline const char* phaseName(processes::DeepEtchPhase p){using P=processes::DeepEtchPhase;switch(p){case P::Coat:return "Coat";case P::Clear:return "Clear film";case P::Remove:return "Remove silicon";case P::Continuous:return "Continuous";}return "Invalid";}
inline bool continuousMode(Mode m){return m==Mode::PECVD||m==Mode::ICPCVD;}
inline bool depositionMode(Mode m){return continuousMode(m)||m==Mode::ALD;}
inline processes::ContinuousDeposition continuousStyle(Mode m){return m==Mode::PECVD?processes::ContinuousDeposition::ParallelPlate:processes::ContinuousDeposition::InductiveRemote;}
inline const char* surfacePhaseName(processes::SurfacePhase p){
    using P=processes::SurfacePhase;switch(p){case P::DoseA:return "Dose A";case P::PurgeA:return "Purge A";case P::DoseB:return "Dose B";case P::PurgeB:return "Purge B";case P::Complete:return "Complete";}return "Invalid";
}
inline bool biasEditable(Mode m){return m!=Mode::NanoCVD&& m!=Mode::CapacitiveRIE&&m!=Mode::CapacitivePE&&m!=Mode::PolishOrdinary&&!deepMode(m)&&!depositionMode(m);}
inline bool spreadEditable(Mode m){return !polishMode(m)&&!deepMode(m)&&!depositionMode(m);}
inline processes::EtchMode processMode(Mode m){
    switch(m){case Mode::CobraICP:return processes::EtchMode::CobraICP;
    case Mode::CapacitiveRIE:return processes::EtchMode::CapacitiveRIE;
    case Mode::CapacitivePE:return processes::EtchMode::CapacitivePE;
    default:throw std::invalid_argument("reference operation has no chamber topology");}
}
inline const char* shortName(Mode m){
    switch(m){case Mode::ReferenceEtch:return "Reference etch";case Mode::CobraICP:return "Cobra ICP-RIE";
    case Mode::CapacitiveRIE:return "Capacitive RIE";case Mode::CapacitivePE:return "Capacitive PE";
    case Mode::ReferenceDeposit:return "Reference film";case Mode::PolishOrdinary:return "Ordinary SiC removal";case Mode::PolishSelective:return "PPDE-inspired selective";case Mode::CyclicDRIE:return "Cyclic DRIE";case Mode::UnprotectedDRIE:return "Unprotected deep etch";case Mode::SmoothDRIE:return "Straight-ray reference";case Mode::PECVD:return "PECVD";case Mode::ICPCVD:return "ICPCVD";case Mode::ALD:return "Cyclic ALD";case Mode::NanoCVD:return "NanoCVD patterned growth";case Mode::BeamEtch:return "IBE virtual removal";case Mode::BeamDeposit:return "IBD virtual transfer";default:return "Invalid";}
}
inline bool fieldMode(Mode m){return named(m)||continuousMode(m)||m==Mode::ReferenceEtch||m==Mode::ReferenceDeposit;}
// A deliberately bounded two-stage authorable *virtual* cell-work sequence.
struct SequenceStage {
    Mode mode=Mode::ReferenceEtch;
    unsigned source=0, goal=1, turnLimit=1;
    bool operator==(const SequenceStage&) const=default;
};
struct SequencePlan {
    SequenceStage preparation, coating;
    bool operator==(const SequencePlan&) const=default;
};
enum class SequenceState { None, Paused, Ready, Blocked, Complete };
struct SequenceProgress {
    SequenceState state=SequenceState::None;
    unsigned stage=0;
    std::uint64_t turns=0, accepted=0;
};
inline bool sequencePreparation(Mode m){return m==Mode::ReferenceEtch||named(m)||polishMode(m);}
inline bool sequenceCoating(Mode m){return m==Mode::ReferenceDeposit||continuousMode(m);}
inline bool validSequence(const SequencePlan& p){
    auto stage=[](const SequenceStage& s){return s.source<=100&&s.goal>0&&s.goal<=10000&&s.turnLimit>0&&s.turnLimit<=1000;};
    return sequencePreparation(p.preparation.mode)&&sequenceCoating(p.coating.mode)&&stage(p.preparation)&&stage(p.coating);
}
class Session {
    Lab lab_{examples::layeredMesa().reference};
    std::optional<Lab> afterEtch_;
    std::vector<processes::FeatureWindow> regions_;
    std::optional<SequencePlan> sequence_;
    bool sequencePaused_=true;
    void clearWorkflow(){afterEtch_.reset();regions_.clear();}
    static bool sameEntry(const HistoryEntry& a,const HistoryEntry& b){
        const auto& x=a.delta;const auto& y=b.delta;
        return a.controls==b.controls&&a.profile==b.profile&&x.emitted==y.emitted&&x.etched==y.etched&&
          x.deposited==y.deposited&&x.escaped==y.escaped&&x.blocked==y.blocked&&x.rejected==y.rejected&&
          a.surfaceCommit==b.surfaceCommit&&a.emittedA==b.emittedA&&a.activatedA==b.activatedA&&a.nanoShape==b.nanoShape&&a.beamState==b.beamState;
    }
    void validateWorkflow()const{
        if(!afterEtch_)return;
        if(mode_!=Mode::ReferenceDeposit&&!continuousMode(mode_)&&effective().operation!=Operation::Etch)throw std::runtime_error("unsupported workflow mode");
        const auto& c=*afterEtch_;const auto& h=lab_.history();const auto& e=c.history();
        if(c.reference()!=lab_.reference()||e.empty()||e.size()>h.size()||c.ledger().emittedFilm||
           c.controls().operation!=Operation::Etch||
           !std::equal(e.begin(),e.end(),h.begin(),sameEntry)||
           std::any_of(e.begin(),e.end(),[](const auto& x){return x.controls.operation!=Operation::Etch;})||
           std::any_of(h.begin()+e.size(),h.end(),[](const auto& x){return x.controls.operation!=Operation::Deposit;})||
           c.etchRemaining()!=lab_.etchRemaining()||c.filmRemaining()+c.ledger().emittedFilm!=lab_.filmRemaining()+lab_.ledger().emittedFilm)
            throw std::runtime_error("invalid retained workflow checkpoint");
        (void)processes::measureWorkflow(lab_.reference(),c.section(),lab_.section(),regions_);
    }
    Mode mode_=Mode::CobraICP;
    std::optional<processes::Field> field_;
    LaunchColumns fieldColumns_;
    void rebuildFieldColumns(){if(field_)fieldColumns_=projectField(*field_,lab_.section().width);else fieldColumns_.clear();}
    std::array<Knobs,modeCount> knobs_{};
    processes::DeepEtchCursor deepCursor_{};
    std::optional<SurfaceTransaction> surface_;
    std::optional<processes::NanoGrowth> nano_;
    static constexpr std::uint64_t nanoStock=600,beamStock=960;
    std::optional<processes::BeamExchange> beam_;
    static processes::BeamControls decodeBeam(unsigned state){
        auto k=state-1; return {true,bool(k&1),bool(k&2),int(k/4)-2};
    }
    static unsigned encodeBeam(processes::BeamControls c){return 1+4*(c.tilt+2)+(c.facesSample?2:0)+(c.targetOn?1:0);}
    static Delta beamDelta(const processes::BeamLedger& a,const processes::BeamLedger& b){
        return {b.issued-a.issued,b.removed-a.removed,b.deposited-a.deposited,
            b.wall-a.wall+b.escaped-a.escaped,b.blocked-a.blocked,b.targetOff-a.targetOff+b.targetEmpty-a.targetEmpty};
    }
    std::optional<processes::BeamExchange> rebuildBeam(Mode mode)const{
        if(!beamMode(mode)||lab_.reference()!=examples::beamFacet())return std::nullopt;
        const bool etch=mode==Mode::BeamEtch;
        if((etch?lab_.etchRemaining()+lab_.ledger().emittedEtch:lab_.filmRemaining()+lab_.ledger().emittedFilm)!=beamStock)return std::nullopt;
        std::vector<unsigned> target;if(!etch)target.assign(lab_.reference().width,16);
        processes::BeamExchange b(lab_.reference(),etch?processes::BeamMode::Removal:processes::BeamMode::TargetTransfer,beamStock,target);
        for(const auto& e:lab_.history()){
            if(!e.beamState||e.controls.operation!=(etch?Operation::Etch:Operation::Deposit))return std::nullopt;
            auto prev=b.ledger();b.advance(static_cast<unsigned>(e.delta.emitted),decodeBeam(e.beamState));
            auto d=beamDelta(prev,b.ledger());const auto& x=e.delta;
            if(d.emitted!=x.emitted||d.etched!=x.etched||d.deposited!=x.deposited||d.blocked!=x.blocked||d.escaped!=x.escaped||d.rejected!=x.rejected)return std::nullopt;
        }
        if(!b.balanced()||b.section()!=lab_.section()||b.remaining()!=(etch?lab_.etchRemaining():lab_.filmRemaining()))return std::nullopt;
        return b;
    }

    static examples::NanoFixture nanoFixture(bool unseeded=false){
        auto f=examples::patternedNanoFixture();
        if(unseeded){f.section.specimen="Illustrative ZnO unseeded control";f.seeds.clear();}
        return f;
    }
    std::optional<processes::NanoGrowth> rebuildNano()const{
        auto f=nanoFixture();
        if(lab_.reference()!=f.section){f=nanoFixture(true);if(lab_.reference()!=f.section)return std::nullopt;}
        if(lab_.filmRemaining()+lab_.ledger().emittedFilm!=nanoStock)return std::nullopt;
        processes::NanoGrowth grow(f.section,f.seeds,nanoStock);
        for(const auto& e:lab_.history()){
            if(!e.nanoShape)return std::nullopt;
            auto d=grow.advance(static_cast<unsigned>(e.delta.emitted),e.nanoShape==1?processes::NanoShape::Axial:processes::NanoShape::Fanned);
            if(d.emitted!=e.delta.emitted||d.deposited!=e.delta.deposited||d.unused!=e.delta.rejected)return std::nullopt;
        }
        if(grow.section()!=lab_.section()||grow.remaining()!=lab_.filmRemaining()||!grow.balanced())return std::nullopt;
        return grow;
    }
    static constexpr unsigned surfaceReach=512;
    void restoreSurface(unsigned phase,std::uint64_t a,std::uint64_t b){
        using P=processes::SurfacePhase;
        if(phase<1||phase>3||!a||a>400||b>400||(phase<3&&b)||(phase==3&&!b))
            throw std::runtime_error("invalid saved surface phase");
        surface_.emplace(lab_,surfaceReach,surfaceReach);
        surface_->doseEnd(a);
        if(phase>=2)surface_->purge();
        if(phase==3)surface_->doseEnd(b);
        if(surface_->cycle().ledgerA().emitted!=a||surface_->cycle().ledgerB().emitted!=b||
           surface_->cycle().phase()!=static_cast<P>(phase))throw std::runtime_error("surface phase disagrees with inventory");
    }
    processes::DeepEtchKnobs deepKnobs() const {return {knobs_[id(mode_)].source,2,4,6};}
    void resetCursor(){if(deepMode(mode_))deepCursor_=processes::initialDeepEtchCursor(deepStyle(mode_));}
    // Verify the cursor against actual recorded phase profiles. Only emitting steps advance.
    // Source may be changed between steps; numerical phase durations are fixed for this trial.
    void verifyDeepHistory() const {
        using P=processes::DeepEtchPhase;
        auto style=deepStyle(mode_);
        auto expected=processes::initialDeepEtchCursor(style);
        for(const auto& entry:lab_.history()){
            auto k=deepKnobs();k.activity=entry.controls.source;
            auto plan=processes::deepEtchPlan(style,expected.phase,k);
            if(entry.controls!=plan.controls||entry.profile!=plan.profile)
                throw std::runtime_error("deep phase history disagrees with model");
            if(!entry.delta.emitted)continue;
            unsigned limit=expected.phase==P::Coat?k.coatTicks:expected.phase==P::Clear?k.clearTicks:expected.phase==P::Remove?k.removeTicks:1;
            if(++expected.phaseTick!=limit)continue;
            expected.phaseTick=0;
            if(expected.phase==P::Coat)expected.phase=P::Clear;
            else if(expected.phase==P::Clear)expected.phase=P::Remove;
            else if(expected.phase==P::Remove){expected.phase=P::Coat;++expected.completedCycles;}
        }
        if(expected!=deepCursor_)throw std::runtime_error("deep phase cursor disagrees with material history");
    }
    processes::EtchKnobs processKnobs()const{
        const auto& k=knobs_[id(mode_)];
        return {k.source,mode_==Mode::CobraICP?std::optional<unsigned>{k.bias}:std::nullopt,k.spread};
    }
    processes::PolishLaw polish()const{
        const auto& k=knobs_[id(mode_)];
        return processes::polishLaw({k.source,k.bias},mode_==Mode::PolishSelective);
    }
    Controls effective() const {
        if(deepMode(mode_))return processes::deepEtchPlan(deepStyle(mode_),deepCursor_.phase,deepKnobs()).controls;
        if(polishMode(mode_))return polish().controls;
        if(continuousMode(mode_))return processes::continuousDepositionPlan(continuousStyle(mode_),knobs_[id(mode_)].source).controls;
        if(mode_==Mode::ALD)return {Operation::Deposit,knobs_[id(mode_)].source,0,0};
        if(beamMode(mode_)){const auto& k=knobs_[id(mode_)];return {mode_==Mode::BeamEtch?Operation::Etch:Operation::Deposit,k.source,k.bias,k.spread};}
        if(mode_==Mode::NanoCVD)return {Operation::Deposit,knobs_[id(mode_)].source,0,knobs_[id(mode_)].spread};
        if(named(mode_))return processes::planEtch(processMode(mode_),processKnobs()).controls;
        const auto& k=knobs_[id(mode_)];
        return {mode_==Mode::ReferenceDeposit?Operation::Deposit:Operation::Etch,k.source,k.bias,k.spread};
    }
    void sync(){if(!lab_.setControls(effective()))throw std::logic_error("invalid effective controls");}
    // Only the admitted simple etch/film paths participate; retain the actual
    // model's profile and all inventory rules. No synthetic progress entries.
    std::pair<Controls,SourceProfile> sequenceProfile(Mode m) const {
        const auto& k=knobs_[id(m)];
        if(named(m)){
            auto p=processes::planEtch(processMode(m),{k.source,m==Mode::CobraICP?std::optional<unsigned>{k.bias}:std::nullopt,k.spread});
            return {p.controls,p.profile};
        }
        if(polishMode(m)){
            auto p=processes::polishLaw({k.source,k.bias},m==Mode::PolishSelective);
            return {p.controls,processes::canonicalPolishProfile(p)};
        }
        if(continuousMode(m)){
            auto p=processes::continuousDepositionPlan(continuousStyle(m),k.source);
            return {p.controls,p.profile};
        }
        Controls c{m==Mode::ReferenceDeposit?Operation::Deposit:Operation::Etch,k.source,k.bias,k.spread};
        return {c,referenceProfile(c)};
    }
    void sequenceSelect(const SequenceStage& stage){
        mode_=stage.mode;knobs_[id(mode_)].source=stage.source;sync();
    }
    void validateSequence()const{
        if(!sequence_)return;
        const auto& p=*sequence_;
        if(!validSequence(p)||surface_||nano_||beam_||(field_&&!fieldMode(p.preparation.mode))||
            knobs_[id(p.preparation.mode)].source!=p.preparation.source||
            knobs_[id(p.coating.mode)].source!=p.coating.source||
            mode_!=(afterEtch_?p.coating.mode:p.preparation.mode))
            throw std::runtime_error("incompatible saved sequence");
        const auto split=afterEtch_?afterEtch_->tick():lab_.tick();
        const auto& h=lab_.history();
        auto verify=[&](const SequenceStage& stage,std::size_t begin,std::size_t end){
            if(end<begin||end>h.size()||end-begin>stage.turnLimit)throw std::runtime_error("invalid sequence turn count");
            const auto [controls,profile]=sequenceProfile(stage.mode);
            std::uint64_t accepted=0;
            for(auto i=begin;i<end;++i){
                const auto& e=h[i];
                if(accepted>=stage.goal||e.controls!=controls||e.profile!=profile||!e.delta.emitted||
                    e.surfaceCommit||e.nanoShape||e.beamState)throw std::runtime_error("sequence history disagrees with authored stage");
                accepted+=e.delta.etched+e.delta.deposited;
            }
            return accepted;
        };
        const auto removed=verify(p.preparation,0,split);
        if((afterEtch_&&removed<p.preparation.goal)||(!afterEtch_&&lab_.ledger().acceptedFilm))
            throw std::runtime_error("sequence checkpoint disagrees with achieved work");
        if(afterEtch_)(void)verify(p.coating,split,h.size());
    }
public:
    Session(){sync();}
    // A copied pending ALD transaction would retain a token from the old Lab.
    Session(const Session&)=delete;
    Session& operator=(const Session&)=delete;
    Session(Session&&)=default;
    Session& operator=(Session&&)=default;
    const Lab& lab()const{return lab_;}
    Mode mode()const{return mode_;}
    const Lab* afterEtch()const{return afterEtch_?&*afterEtch_:nullptr;}
    const auto& regions()const{return regions_;}
    bool setRegions(std::vector<processes::FeatureWindow> next){
        if(next.empty()||next.size()>3)return false;
        int last=0;for(auto w:next){if(w.begin<last||w.end<=w.begin||w.end>lab_.section().width)return false;last=w.end;}
        regions_=std::move(next);return true;
    }
    bool captureAfterEtch(){return !sequence_&&captureAfterEtchInternal();}
private:
    bool captureAfterEtchInternal(){
        if(afterEtch_||!lab_.tick()||effective().operation!=Operation::Etch||surface_||
           deepMode(mode_)||beamMode(mode_)||lab_.ledger().emittedFilm||
           std::any_of(lab_.history().begin(),lab_.history().end(),[](const auto& e){return e.controls.operation!=Operation::Etch;}))return false;
        if(regions_.empty()){const int w=lab_.section().width;if(w<3)setRegions({{0,w}});else setRegions({{0,w/3},{w/3,2*w/3},{2*w/3,w}});}
        afterEtch_=lab_;try{validateWorkflow();}catch(...){afterEtch_.reset();throw;}return true;
    }
public:
    const SequencePlan* sequence()const{return sequence_?&*sequence_:nullptr;}
    SequenceProgress sequenceProgress()const{
        if(!sequence_)return {};
        const auto stage=afterEtch_?1u:0u;
        const auto& selected=stage?sequence_->coating:sequence_->preparation;
        const auto turns=lab_.tick()-(afterEtch_?afterEtch_->tick():0);
        const auto accepted=stage?lab_.ledger().acceptedFilm:lab_.ledger().acceptedEtch;
        const bool complete=stage&&accepted>=selected.goal;
        // If checkpoint allocation was interrupted after an accepted turn,
        // retry the boundary without emitting again, even at the turn limit.
        const bool pendingBookmark=!stage&&accepted>=selected.goal;
        const bool blocked=!pendingBookmark&&(turns>=selected.turnLimit||!selected.source||
            !(stage?lab_.filmRemaining():lab_.etchRemaining())||(field_&&!field_->retained));
        return {complete?SequenceState::Complete:blocked?SequenceState::Blocked:
            sequencePaused_?SequenceState::Paused:SequenceState::Ready,stage,turns,accepted};
    }
    // Read-only two-stage work passport. Counters come from committed Lab
    // snapshots, never from requested targets or speculative work.
    std::string sequencePassport()const{
        if(!sequence_)return "No authored virtual sequence.";
        const auto progress=sequenceProgress();
        const auto& prep=sequence_->preparation;
        const auto& coat=sequence_->coating;
        const auto* checkpoint=afterEtch();
        const auto reason=[&](const SequenceStage& stage){
            if(progress.state!=SequenceState::Blocked)return std::string{};
            std::string why;
            auto add=[&](const char* label){if(!why.empty())why+="; ";why+=label;};
            if(progress.turns>=stage.turnLimit)add("turn allowance used");
            if(!stage.source)add("virtual source off");
            if(!(progress.stage?lab_.filmRemaining():lab_.etchRemaining()))add("virtual stock exhausted");
            if(field_&&!field_->retained)add("toy field dark");
            return why;
        };
        auto state=[&](){
            switch(progress.state){
            case SequenceState::Ready:return "Ready";
            case SequenceState::Paused:return "Paused";
            case SequenceState::Blocked:return "Blocked";
            case SequenceState::Complete:return "Complete";
            default:return "None";
            }
        };
        std::ostringstream out;
        out<<"Virtual sequence snapshot (fictional cells, no physical settings)\n";
        auto row=[&](const char* label,const SequenceStage& stage,const char* status,
                     std::uint64_t accepted,std::uint64_t turns){
            out<<label<<": "<<shortName(stage.mode)<<" | "<<status
                <<"\n  Committed cells "<<accepted<<" / "<<stage.goal
                <<" | turns "<<turns<<" / "<<stage.turnLimit<<" | toy source "<<stage.source<<"\n";
        };
        row("Preparation",prep,checkpoint?"Complete (retained)":state(),
            checkpoint?checkpoint->ledger().acceptedEtch:lab_.ledger().acceptedEtch,
            checkpoint?checkpoint->tick():lab_.tick());
        row("Coating",coat,checkpoint?state():"Waiting for checkpoint",
            checkpoint?lab_.ledger().acceptedFilm:0,
            checkpoint?lab_.tick()-checkpoint->tick():0);
        out<<"Retained preparation picture: ";
        if(checkpoint)out<<"tick "<<checkpoint->tick();else out<<"not captured";
        if(!checkpoint&&progress.accepted>=prep.goal)out<<" (boundary pending)";
        if(progress.state==SequenceState::Blocked)out<<"\nBlocked: "<<reason(progress.stage?coat:prep);
        return out.str();
    }
    bool authorSequence(const SequencePlan& p){
        if(sequence_||lab_.tick()||afterEtch_||surface_||!validSequence(p)||
            (field_&&!fieldMode(p.preparation.mode)))return false;
        // Discard fixture-specific *uncommitted* cursor only; no prior operation
        // can be erased because authoring is fresh-state only.
        nano_.reset();beam_.reset();sequence_=p;sequencePaused_=true;
        knobs_[id(p.coating.mode)].source=p.coating.source;
        sequenceSelect(p.preparation);return true;
    }
    bool resumeSequence(){
        const auto state=sequenceProgress().state;
        if(state!=SequenceState::Paused&&state!=SequenceState::Ready)return false;
        sequencePaused_=false;return true;
    }
    bool pauseSequence(){
        if(!sequence_)return false;
        sequencePaused_=true;return true;
    }
    bool clearSequence(){
        if(!sequence_||sequenceProgress().state==SequenceState::Ready)return false;
        sequence_.reset();sequencePaused_=true;return true;
    }
    std::string sequenceText()const{
        if(!sequence_)return "No authored virtual sequence.";
        const auto p=sequenceProgress();const auto& st=p.stage?sequence_->coating:sequence_->preparation;
        const char* state=p.state==SequenceState::Ready?"Ready":p.state==SequenceState::Paused?"Paused":p.state==SequenceState::Complete?"Complete":"Blocked";
        std::ostringstream out;out<<"Sequence: "<<state<<" | "<<(p.stage?"Coating":"Preparation")
            <<" "<<shortName(st.mode)<<" | actual accepted "<<p.accepted<<"/"<<st.goal
            <<" | turns "<<p.turns<<"/"<<st.turnLimit;
        return out.str();
    }
    std::vector<processes::WorkflowReadout> workflow()const{
        if(!afterEtch_)return {};
        return processes::measureWorkflow(lab_.reference(),afterEtch_->section(),lab_.section(),regions_);
    }
    bool shiftRegionBoundary(int column){
        if(regions_.size()!=3||regions_[0].end!=regions_[1].begin||regions_[1].end!=regions_[2].begin)return false;
        auto next=regions_;
        int i=std::abs(column-next[0].end)<=std::abs(column-next[1].end)?0:1;
        if(column<=next[i].begin||column>=next[i+1].end)return false;
        next[i].end=next[i+1].begin=column;return setRegions(std::move(next));
    }
    const Knobs& knobs()const{return knobs_[id(mode_)];}
    Controls effectiveControls()const{return effective();}
    SourceProfile profile()const{
        if(deepMode(mode_))return processes::deepEtchPlan(deepStyle(mode_),deepCursor_.phase,deepKnobs()).profile;
        if(polishMode(mode_))return processes::canonicalPolishProfile(polish());
        if(continuousMode(mode_))return processes::continuousDepositionPlan(continuousStyle(mode_),knobs().source).profile;
        return named(mode_)?processes::planEtch(processMode(mode_),processKnobs()).profile:referenceProfile(effective());
    }
    const processes::Field* field()const{return field_?&*field_:nullptr;}
    const LaunchColumns& fieldColumns()const{return fieldColumns_;}
    bool setField(std::optional<processes::FieldSpec> spec){
        if(sequence_||lab_.tick()||surface_||(spec&&!fieldMode(mode_)))return false;
        if(spec)field_=processes::sampleField(*spec);else field_.reset();
        rebuildFieldColumns();return true;
    }
    bool select(Mode m){
        if(sequence_||id(m)>=modeCount)return false;
        if(m==mode_)return true;
        if(afterEtch_&&m!=Mode::ReferenceDeposit&&!continuousMode(m))return false;
        if(surface_||(field_&&!fieldMode(m)))return false;
        // A cyclic trial has a single verifiable phase history. Preserve it;
        // use Save and Reset before choosing a different operation.
        if(lab_.tick()!=0&&(deepMode(m)||deepMode(mode_)||beamMode(m)||beamMode(mode_)))return false;
        if(beamMode(m)){auto b=rebuildBeam(m);if(!b)return false;beam_=std::move(b);}else beam_.reset();
        if(m==Mode::NanoCVD){
            auto rebuilt=rebuildNano();if(!rebuilt)return false;nano_=std::move(rebuilt);
        }else nano_.reset();
        mode_=m;resetCursor();sync();return true;
    }
    const processes::DeepEtchCursor& deepCursor()const{return deepCursor_;}
    unsigned deepPhaseLimit()const{
        using P=processes::DeepEtchPhase;auto k=deepKnobs();
        return deepCursor_.phase==P::Coat?k.coatTicks:deepCursor_.phase==P::Clear?k.clearTicks:deepCursor_.phase==P::Remove?k.removeTicks:1;
    }
    std::optional<examples::TrenchMetrics> trenchMetrics()const {
        auto f=examples::siliconTrenches();
        if(lab_.reference()!=f.section){f=examples::siliconTrenches(true);if(lab_.reference()!=f.section)return std::nullopt;}
        return examples::measureTrenches(f,lab_.section());
    }
    bool knob(unsigned i,unsigned v){
        if(sequence_||i>2||v>100||(i==1&&!biasEditable(mode_))||(i==2&&!spreadEditable(mode_)))return false;
        auto& k=knobs_[id(mode_)];
        if(i==0)k.source=v;else if(i==1)k.bias=v;else k.spread=v;
        sync();return true;
    }
    processes::SurfacePhase surfacePhase()const{return surface_?surface_->cycle().phase():processes::SurfacePhase::DoseA;}
    const processes::SurfaceCycle* pendingSurface()const{return surface_?&surface_->cycle():nullptr;}
    std::uint64_t surfaceRemainingA()const{return surface_?surface_->cycle().remainingA():lab_.surfaceRemainingA();}
    std::uint64_t surfaceRemainingB()const{return surface_?surface_->cycle().remainingB():lab_.filmRemaining();}
    const processes::NanoGrowth* nanoGrowth()const{return nano_?&*nano_:nullptr;}
    processes::NanoShape nanoShape()const{return knobs().spread>=50?processes::NanoShape::Fanned:processes::NanoShape::Axial;}
    const processes::BeamExchange* beamExchange()const{return beam_?&*beam_:nullptr;}
    processes::BeamControls beamControls()const{
        const auto& k=knobs();return {k.source!=0,k.bias>=25,k.bias>=50,int(std::min(4u,k.spread/20u))-2};
    }
    Delta step(){
        if(!sequence_)return stepCore();
        if(sequenceProgress().state!=SequenceState::Ready)return {};
        // A retained threshold without bookmark (e.g. an interrupted
        // allocation) must finish the transition before performing another turn.
        auto d=(!afterEtch_&&lab_.ledger().acceptedEtch>=sequence_->preparation.goal)?Delta{}:stepCore();
        // A threshold is checked only against real accepted cells. Freeze the
        // exact post-turn reference before switching to the coating stage.
        if(!afterEtch_&&lab_.ledger().acceptedEtch>=sequence_->preparation.goal){
            if(!captureAfterEtchInternal())throw std::logic_error("virtual sequence checkpoint unavailable");
            sequenceSelect(sequence_->coating);
        }
        return d;
    }
private:
    Delta stepCore(){
        if(afterEtch_&&effective().operation!=Operation::Deposit)return {};
        if(field_)return lab_.step(profile(),&fieldColumns_);
        if(beamMode(mode_)){
            if(!beam_)throw std::logic_error("select a fresh beam terrace");
            const unsigned n=(24*knobs().source+99)/100;
            if(!n||!beam_->remaining())return {};
            auto candidate=*beam_;auto c=beamControls();auto prev=candidate.ledger();
            candidate.advance(n,c);auto d=beamDelta(prev,candidate.ledger());
            if(!candidate.balanced())throw std::logic_error("unbalanced beam model");
            auto result=lab_.commitBeam(lab_.revision(),beam_->section(),candidate.section(),d,encodeBeam(c));
            beam_=std::move(candidate);return result;
        }
        if(mode_==Mode::NanoCVD){
            if(!nano_)throw std::logic_error("select a fresh patterned or unseeded specimen");
            const unsigned n=(20*knobs().source+99)/100;
            if(!n||!nano_->remaining())return {};
            auto candidate=*nano_;auto delta=candidate.advance(n,nanoShape());
            auto result=lab_.commitNano(lab_.revision(),nano_->section(),candidate.section(),delta.emitted,nanoShape()==processes::NanoShape::Axial?1:2);
            nano_=std::move(candidate);return result;
        }
        if(continuousMode(mode_))return processes::stepContinuousDeposition(lab_,continuousStyle(mode_),knobs().source);
        if(mode_==Mode::ALD){
            using P=processes::SurfacePhase;
            if(!surface_){
                if(!knobs().source||!surfaceRemainingA()||!surfaceRemainingB())return {};
                surface_.emplace(lab_,surfaceReach,surfaceReach);
            }
            auto phase=surfacePhase();
            if(phase==P::DoseA||phase==P::DoseB){
                if(!knobs().source)return {}; // paused dose, not a phantom phase
                surface_->doseEnd(4u*knobs().source);
                return {};
            }
            if(phase==P::PurgeA){surface_->purge();return {};}
            // Copy first: if commit fails, keep the recoverable pending state.
            auto ready=*surface_;ready.purge();auto d=ready.commit(lab_);
            surface_.reset();return d;
        }
        if(deepMode(mode_)){auto d=processes::stepDeepEtch(lab_,deepStyle(mode_),deepKnobs(),deepCursor_);sync();return d;}
        if(polishMode(mode_))return lab_.step(profile());
        return named(mode_)?processes::stepEtch(lab_,processMode(mode_),processKnobs()):lab_.step();
    }
public:
    struct Endpoint {std::uint64_t target=0,accepted=0,emitted=0;bool reached=false;};
    // A comparative numerical endpoint: one actual weighted packet per event
    // prevents overshooting the accepted-cell target. Source=0 remains zero.
    Endpoint runPolishEndpoint(unsigned increment=300){
        if(sequence_||afterEtch_||!polishMode(mode_)||increment>10000)throw std::invalid_argument("invalid polish endpoint");
        const auto initial=lab_.ledger().acceptedEtch,start=lab_.ledger().emittedEtch;
        const auto target=initial+increment;auto p=profile();p.packetsPerStep=1;
        while(lab_.ledger().acceptedEtch<target&&lab_.etchRemaining()>0){
            if(lab_.step(p).emitted==0)break;
        }
        return {increment,lab_.ledger().acceptedEtch-initial,lab_.ledger().emittedEtch-start,lab_.ledger().acceptedEtch==target};
    }
    std::uint64_t remaining()const{if(mode_==Mode::ALD)return surface_?1:std::min(surfaceRemainingA(),surfaceRemainingB());return effective().operation==Operation::Deposit?lab_.filmRemaining():lab_.etchRemaining();}
    void reset(){sequence_.reset();sequencePaused_=true;clearWorkflow();surface_.reset();lab_.reset();resetCursor();if(mode_==Mode::NanoCVD)nano_=rebuildNano();if(beamMode(mode_))beam_=rebuildBeam(mode_);sync();}
    void sample(Sample s){
        if(sequence_||surface_)throw std::logic_error("clear the sequence or finish pending surface cycle before replacing specimen");
        Section r;
        switch(s){case Sample::InP:r=inpRidge();break;case Sample::Mesa:r=examples::layeredMesa().reference;break;
        case Sample::SealedMesa:r=examples::layeredMesa(true).reference;break;
        case Sample::SiCDamaged:r=examples::canonicalSiC(true,false);r.specimen="SiC damaged preparation trial";break;
        case Sample::SiCClean:r=examples::canonicalSiC(false,false);r.specimen="SiC undamaged geometry control";break;
        case Sample::SiCSealed:r=examples::canonicalSiC(true,true);r.specimen="SiC sealed damage control";break;
        case Sample::Trench:r=examples::siliconTrenches().section;break;case Sample::SealedTrench:r=examples::siliconTrenches(true).section;break;case Sample::Coating:r=examples::coatingTopography();break;
        case Sample::Beam:r=examples::beamFacet();break;case Sample::Nano:r=nanoFixture().section;break;case Sample::NanoUnseeded:r=nanoFixture(true).section;break;
        default:throw std::invalid_argument("unknown specimen");}
        clearWorkflow();surface_.reset();nano_.reset();beam_.reset();
        const bool nanoSample=s==Sample::Nano||s==Sample::NanoUnseeded;
        if(field_&&(nanoSample||s==Sample::Beam)){field_.reset();fieldColumns_.clear();}
        const bool beamSample=s==Sample::Beam;
        lab_=Lab(std::move(r),20261230,beamSample?beamStock:12000,beamSample?beamStock:nanoSample?nanoStock:12000);
        if(beamSample){if(!beamMode(mode_))mode_=Mode::BeamEtch;beam_=rebuildBeam(mode_);}
        else if(beamMode(mode_))mode_=Mode::ReferenceEtch;
        if(nanoSample){mode_=Mode::NanoCVD;nano_=rebuildNano();}
        else if(mode_==Mode::NanoCVD)mode_=Mode::ReferenceDeposit;
        resetCursor();rebuildFieldColumns();sync();
    }
    // Explicitly start a fresh, authored toy drawing. A worked trial needs
    // an explicit replacement decision; active programs and pending surface
    // transactions must be resolved first. Construct before committing.
    bool authorGallery(const examples::GalleryDrawing& drawing, bool replaceWorkedTrial=false){
        if(sequence_||surface_||((lab_.tick()||afterEtch_)&&!replaceWorkedTrial)||
           !examples::validGalleryBay(drawing.left)||!examples::validGalleryBay(drawing.right))return false;
        Session next;
        next.lab_=Lab(examples::layerGallery(drawing));
        next.mode_=Mode::ReferenceEtch;
        if(!next.setRegions(examples::galleryWindows()))throw std::logic_error("invalid gallery regions");
        next.sync();
        *this=std::move(next);
        return true;
    }
    // Fresh fictional picture only: cannot erase worked state, pending state,
    // sequence plans or an aligned severity plane. Never edits live cells.
    bool authorFreshPicture(const Section& expected,std::span<const examples::PictureStroke> strokes){
        if(sequence_||surface_||lab_.tick()||afterEtch_||lab_.reference()!=expected)return false;
        return installFreshPicture(examples::acceptFreshPicture(expected,lab_.reference(),strokes));
    }
    bool authorFreshPicture(const Section& expected,std::span<const PictureOperation> ops){
        if(sequence_||surface_||lab_.tick()||afterEtch_||lab_.reference()!=expected)return false;
        return installFreshPicture(previewPictureOperations(expected,ops));
    }
private:
    bool installFreshPicture(std::optional<examples::FreshPicturePreview> preview){
        if(!preview||!preview->changedCoordinates)return false;
        preview->picture.specimen="Fresh fictional colour picture";
        Session next;
        next.lab_=Lab(std::move(preview->picture));
        next.mode_=Mode::ReferenceEtch;
        const int w=next.lab_.reference().width;
        if(!next.setRegions(w<3?std::vector<processes::FeatureWindow>{{0,w}}:
                                  std::vector<processes::FeatureWindow>{{0,w/3},{w/3,2*w/3},{2*w/3,w}}))
            throw std::logic_error("invalid picture regions");
        next.sync();
        *this=std::move(next);
        return true;
    }
public:
    bool canEditMask()const{
        const auto& r=lab_.reference();
        if(sequence_||surface_||lab_.tick()!=0||r.width!=96||r.height!=58)return false;
        if(!r.count()[static_cast<unsigned>(Material::AlGaN)]||!r.count()[static_cast<unsigned>(Material::GaN)])return false;
        for(int x=0;x<r.width;x++)if(r.at(x,17)!=Material::Empty&&r.at(x,17)!=Material::Mask)return false;
        return true;
    }
    bool editMaskColumn(int x){
        if(!canEditMask()||x<0||x>=lab_.reference().width)return false;
        auto s=lab_.reference(); auto& m=s.cells[17*s.width+x];m=m==Material::Mask?Material::Empty:Material::Mask;
        s.specimen="GaN/AlGaN edited mask (fresh trial)";
        // Explicit fresh editable specimen: default normalized seed/stocks, no
        // history can be silently dropped because only tick-zero is editable.
        clearWorkflow();lab_=Lab(std::move(s));sync();return true;
    }
    void save(std::ostream& out)const{
        const bool damageHistory=std::any_of(lab_.history().begin(),lab_.history().end(),[](const HistoryEntry& e){return std::any_of(e.profile.damageBonus.begin(),e.profile.damageBonus.end(),[](auto v){return v!=0;});});
        const bool extended=id(mode_)>=legacyModeCount||!lab_.reference().damage.empty()||damageHistory||
            knobs_[id(Mode::PolishOrdinary)]!=Knobs{}||knobs_[id(Mode::PolishSelective)]!=Knobs{};
        const bool deep=deepMode(mode_)||knobs_[id(Mode::CyclicDRIE)]!=Knobs{}||knobs_[id(Mode::UnprotectedDRIE)]!=Knobs{}||knobs_[id(Mode::SmoothDRIE)]!=Knobs{};
        const bool dep=depositionMode(mode_)||lab_.surfaceCycles()||knobs_[id(Mode::PECVD)]!=Knobs{}||knobs_[id(Mode::ICPCVD)]!=Knobs{}||knobs_[id(Mode::ALD)]!=Knobs{};
        const bool nano=id(mode_)==id(Mode::NanoCVD)||knobs_[id(Mode::NanoCVD)]!=Knobs{}||
            std::any_of(lab_.history().begin(),lab_.history().end(),[](const HistoryEntry& e){return e.nanoShape!=0;});
        const bool beam=beamMode(mode_)||knobs_[id(Mode::BeamEtch)]!=Knobs{}||knobs_[id(Mode::BeamDeposit)]!=Knobs{};
        const unsigned version=sequence_?9:(afterEtch_||!regions_.empty())?8:field_?7:beam?6:nano?5:dep?4:deep?3:extended?2:1;
        out<<"SIFT_PLASMA_SESSION "<<version<<'\n'<<id(mode_)<<'\n';
        for(unsigned i=0;i<(version>=6?modeCount:version==5?nanoModeCount:version==4?depositionModeCount:version==3?deepModeCount:version==2?damageModeCount:legacyModeCount);i++){const auto& k=knobs_[i];out<<k.source<<' '<<k.bias<<' '<<k.spread<<'\n';}
        if(deepMode(mode_))processes::saveDeepEtchCursor(out,deepStyle(mode_),deepKnobs(),deepCursor_);
        if(version>=4){
            auto p=pendingSurface();
            out<<(p?static_cast<unsigned>(p->phase()):0)<<' '<<(p?p->ledgerA().emitted:0)<<' '<<(p?p->ledgerB().emitted:0)<<'\n';
        }
        if(version>=8)out<<bool(field_)<<'\n';
        if(field_){const auto& f=field_->spec;out<<static_cast<unsigned>(f.family)<<' '<<f.radius<<' '<<f.sourceX<<' '<<f.sourceY<<' '<<f.sinkX<<' '<<f.sinkY<<' '<<f.sourceWeight<<' '<<f.sinkWeight<<' '<<f.spread<<'\n';}
        if(version>=8){
            out<<regions_.size();for(auto w:regions_)out<<' '<<w.begin<<' '<<w.end;out<<'\n';
            out<<bool(afterEtch_)<<'\n';
            if(afterEtch_){std::ostringstream checkpoint;afterEtch_->save(checkpoint);out<<std::quoted(checkpoint.str())<<'\n';}
        }
        if(version==9){
            out<<sequencePaused_<<'\n';
            for(const auto& st:{sequence_->preparation,sequence_->coating})
                out<<id(st.mode)<<' '<<st.source<<' '<<st.goal<<' '<<st.turnLimit<<'\n';
        }
        lab_.save(out);
    }
    static Session load(std::istream& in,bool& legacy){
        std::string bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        std::istringstream head(bytes);std::string magic;unsigned version;
        if(!(head>>magic>>version))throw std::runtime_error("invalid session");
        Session result;
        if(magic=="SIFT_PLASMA"){
            std::istringstream raw(bytes);result.lab_=Lab::load(raw);auto c=result.lab_.controls();
            if(std::any_of(result.lab_.history().begin(),result.lab_.history().end(),[](const auto& e){return e.beamState!=0;}))throw std::runtime_error("beam history requires session wrapper");
            result.mode_=c.operation==Operation::Etch?Mode::ReferenceEtch:Mode::ReferenceDeposit;
            result.knobs_[id(result.mode_)]={c.source,c.bias,c.spread};result.sync();legacy=true;return result;
        }
        if(magic!="SIFT_PLASMA_SESSION"||(version!=1&&version!=2&&version!=3&&version!=4&&version!=5&&version!=6&&version!=7&&version!=8&&version!=9))throw std::runtime_error("unknown session version");
        unsigned m;if(!(head>>m)||m>=(version==1?legacyModeCount:version==2?damageModeCount:version==3?deepModeCount:version==4?depositionModeCount:version==5?nanoModeCount:modeCount))throw std::runtime_error("invalid session mode");
        result.mode_=static_cast<Mode>(m);
        for(unsigned i=0;i<(version==1?legacyModeCount:version==2?damageModeCount:version==3?deepModeCount:version==4?depositionModeCount:version==5?nanoModeCount:modeCount);++i){auto& k=result.knobs_[i];
            if(!(head>>k.source>>k.bias>>k.spread)||k.source>100||k.bias>100||k.spread>100)
                throw std::runtime_error("invalid session knobs");
        }
        if(deepMode(result.mode_)){
            processes::DeepEtchStyle style;processes::DeepEtchKnobs k;
            processes::loadDeepEtchCursor(head,style,k,result.deepCursor_);
            if(style!=deepStyle(result.mode_)||k!=result.deepKnobs())throw std::runtime_error("deep phase identity disagrees with session");
        }
        unsigned surfacePhase=0;std::uint64_t a=0,b=0;
        if(version>=4&&(!(head>>surfacePhase>>a>>b)||surfacePhase>3||
            (!surfacePhase&&(a||b))||(surfacePhase&&result.mode_!=Mode::ALD)))throw std::runtime_error("invalid pending coating header");
        unsigned hasField=version==7;
        if(version>=8&&(!(head>>hasField)||hasField>1))throw std::runtime_error("invalid field flag");
        if(hasField){
            processes::FieldSpec f;unsigned family;
            if(!fieldMode(result.mode_)||!(head>>family>>f.radius>>f.sourceX>>f.sourceY>>f.sinkX>>f.sinkY>>f.sourceWeight>>f.sinkWeight>>f.spread)||family>3)
                throw std::runtime_error("invalid saved field setup");
            f.family=static_cast<processes::FieldFamily>(family);
            result.field_=processes::sampleField(f);
        }
        std::vector<processes::FeatureWindow> windows;
        if(version>=8){
            unsigned n,checkpoint;if(!(head>>n)||n>3)throw std::runtime_error("invalid region count");
            for(unsigned i=0;i<n;++i){processes::FeatureWindow w;if(!(head>>w.begin>>w.end))throw std::runtime_error("invalid region");windows.push_back(w);}
            if(!(head>>checkpoint)||checkpoint>1)throw std::runtime_error("invalid checkpoint flag");
            if(checkpoint){std::string saved;if(!(head>>std::quoted(saved)))throw std::runtime_error("invalid checkpoint body");std::istringstream body(saved);result.afterEtch_=Lab::load(body);}
        }
        if(version==9){
            unsigned paused;
            SequencePlan p;
            if(!(head>>paused)||paused>1)throw std::runtime_error("invalid sequence pause flag");
            for(auto* st:{&p.preparation,&p.coating}){
                unsigned m;
                if(!(head>>m>>st->source>>st->goal>>st->turnLimit)||m>=modeCount)throw std::runtime_error("invalid sequence stage");
                st->mode=static_cast<Mode>(m);
            }
            if(!validSequence(p))throw std::runtime_error("invalid sequence plan");
            result.sequence_=p;result.sequencePaused_=paused!=0;
        }
        result.lab_=Lab::load(head);
        if(!windows.empty()&&!result.setRegions(std::move(windows)))throw std::runtime_error("invalid saved regions");
        result.validateWorkflow();
        result.rebuildFieldColumns();
        if(surfacePhase)result.restoreSurface(surfacePhase,a,b);
        if(result.mode_==Mode::NanoCVD){
            result.nano_=result.rebuildNano();
            if(!result.nano_)throw std::runtime_error("growth history does not match seeded geometry or inventory");
        }
        if(beamMode(result.mode_)){result.beam_=result.rebuildBeam(result.mode_);if(!result.beam_)throw std::runtime_error("beam history does not match canonical geometry or inventory");}
        else if(std::any_of(result.lab_.history().begin(),result.lab_.history().end(),[](const auto& e){return e.beamState!=0;}))throw std::runtime_error("beam history requires beam mode");
        if(deepMode(result.mode_))result.verifyDeepHistory();
        result.validateSequence();
        if(result.lab_.controls()!=result.effective())throw std::runtime_error("session controls do not match retained model");
        legacy=false;return result;
    }
};
}

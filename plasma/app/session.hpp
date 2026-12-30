// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "model/lab.hpp"
#include "processes/etch_modes.hpp"
#include "examples/mesa_fixture.hpp"
#include "processes/ppde.hpp"
#include "examples/sic_fixture.hpp"
#include "processes/drie.hpp"
#include "examples/silicon_trench.hpp"
#include <array>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace sift::plasma::app {
enum class Mode : unsigned { ReferenceEtch, CobraICP, CapacitiveRIE, CapacitivePE, ReferenceDeposit, PolishOrdinary, PolishSelective, CyclicDRIE, UnprotectedDRIE, SmoothDRIE, Count };
enum class Sample : unsigned { InP, Mesa, SealedMesa, SiCDamaged, SiCClean, SiCSealed, Trench, SealedTrench };
constexpr unsigned modeCount=static_cast<unsigned>(Mode::Count), legacyModeCount=5, damageModeCount=7;
constexpr unsigned id(Mode m) {return static_cast<unsigned>(m);}
struct Knobs {unsigned source=70,bias=75,spread=20; bool operator==(const Knobs&) const=default;};
inline bool named(Mode m){return m==Mode::CobraICP||m==Mode::CapacitiveRIE||m==Mode::CapacitivePE;}
inline bool polishMode(Mode m){return m==Mode::PolishOrdinary||m==Mode::PolishSelective;}
inline bool deepMode(Mode m){return m==Mode::CyclicDRIE||m==Mode::UnprotectedDRIE||m==Mode::SmoothDRIE;}
inline processes::DeepEtchStyle deepStyle(Mode m){if(!deepMode(m))throw std::invalid_argument("not a deep etch mode");return static_cast<processes::DeepEtchStyle>(id(m)-id(Mode::CyclicDRIE));}
inline const char* phaseName(processes::DeepEtchPhase p){using P=processes::DeepEtchPhase;switch(p){case P::Coat:return "Coat";case P::Clear:return "Clear film";case P::Remove:return "Remove silicon";case P::Continuous:return "Continuous";}return "Invalid";}
inline bool biasEditable(Mode m){return m!=Mode::CapacitiveRIE&&m!=Mode::CapacitivePE&&m!=Mode::PolishOrdinary&&!deepMode(m);}
inline bool spreadEditable(Mode m){return !polishMode(m)&&!deepMode(m);}
inline processes::EtchMode processMode(Mode m){
    switch(m){case Mode::CobraICP:return processes::EtchMode::CobraICP;
    case Mode::CapacitiveRIE:return processes::EtchMode::CapacitiveRIE;
    case Mode::CapacitivePE:return processes::EtchMode::CapacitivePE;
    default:throw std::invalid_argument("reference operation has no chamber topology");}
}
inline const char* shortName(Mode m){
    switch(m){case Mode::ReferenceEtch:return "Reference etch";case Mode::CobraICP:return "Cobra ICP-RIE";
    case Mode::CapacitiveRIE:return "Capacitive RIE";case Mode::CapacitivePE:return "Capacitive PE";
    case Mode::ReferenceDeposit:return "Reference film";case Mode::PolishOrdinary:return "Ordinary SiC removal";case Mode::PolishSelective:return "PPDE-inspired selective";case Mode::CyclicDRIE:return "Cyclic DRIE";case Mode::UnprotectedDRIE:return "Unprotected deep etch";case Mode::SmoothDRIE:return "Straight-ray reference";default:return "Invalid";}
}
class Session {
    Lab lab_{examples::layeredMesa().reference};
    Mode mode_=Mode::CobraICP;
    std::array<Knobs,modeCount> knobs_{};
    processes::DeepEtchCursor deepCursor_{};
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
        if(named(mode_))return processes::planEtch(processMode(mode_),processKnobs()).controls;
        const auto& k=knobs_[id(mode_)];
        return {mode_==Mode::ReferenceDeposit?Operation::Deposit:Operation::Etch,k.source,k.bias,k.spread};
    }
    void sync(){if(!lab_.setControls(effective()))throw std::logic_error("invalid effective controls");}
public:
    Session(){sync();}
    const Lab& lab()const{return lab_;}
    Mode mode()const{return mode_;}
    const Knobs& knobs()const{return knobs_[id(mode_)];}
    Controls effectiveControls()const{return effective();}
    SourceProfile profile()const{
        if(deepMode(mode_))return processes::deepEtchPlan(deepStyle(mode_),deepCursor_.phase,deepKnobs()).profile;
        if(polishMode(mode_))return processes::canonicalPolishProfile(polish());
        return named(mode_)?processes::planEtch(processMode(mode_),processKnobs()).profile:referenceProfile(effective());
    }
    bool select(Mode m){
        if(id(m)>=modeCount)return false;
        if(m==mode_)return true;
        // A cyclic trial has a single verifiable phase history. Preserve it;
        // use Save and Reset before choosing a different operation.
        if(lab_.tick()!=0&&(deepMode(m)||deepMode(mode_)))return false;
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
        if(i>2||v>100||(i==1&&!biasEditable(mode_))||(i==2&&!spreadEditable(mode_)))return false;
        auto& k=knobs_[id(mode_)];
        if(i==0)k.source=v;else if(i==1)k.bias=v;else k.spread=v;
        sync();return true;
    }
    Delta step(){
        if(deepMode(mode_)){auto d=processes::stepDeepEtch(lab_,deepStyle(mode_),deepKnobs(),deepCursor_);sync();return d;}
        if(polishMode(mode_))return lab_.step(profile());
        return named(mode_)?processes::stepEtch(lab_,processMode(mode_),processKnobs()):lab_.step();
    }
    struct Endpoint {std::uint64_t target=0,accepted=0,emitted=0;bool reached=false;};
    // A comparative numerical endpoint: one actual weighted packet per event
    // prevents overshooting the accepted-cell target. Source=0 remains zero.
    Endpoint runPolishEndpoint(unsigned increment=300){
        if(!polishMode(mode_)||increment>10000)throw std::invalid_argument("invalid polish endpoint");
        const auto initial=lab_.ledger().acceptedEtch,start=lab_.ledger().emittedEtch;
        const auto target=initial+increment;auto p=profile();p.packetsPerStep=1;
        while(lab_.ledger().acceptedEtch<target&&lab_.etchRemaining()>0){
            if(lab_.step(p).emitted==0)break;
        }
        return {increment,lab_.ledger().acceptedEtch-initial,lab_.ledger().emittedEtch-start,lab_.ledger().acceptedEtch==target};
    }
    std::uint64_t remaining()const{return effective().operation==Operation::Deposit?lab_.filmRemaining():lab_.etchRemaining();}
    void reset(){lab_.reset();resetCursor();sync();}
    void sample(Sample s){
        Section r;
        switch(s){case Sample::InP:r=inpRidge();break;case Sample::Mesa:r=examples::layeredMesa().reference;break;
        case Sample::SealedMesa:r=examples::layeredMesa(true).reference;break;
        case Sample::SiCDamaged:r=examples::canonicalSiC(true,false);r.specimen="SiC damaged preparation trial";break;
        case Sample::SiCClean:r=examples::canonicalSiC(false,false);r.specimen="SiC undamaged geometry control";break;
        case Sample::SiCSealed:r=examples::canonicalSiC(true,true);r.specimen="SiC sealed damage control";break;
        case Sample::Trench:r=examples::siliconTrenches().section;break;case Sample::SealedTrench:r=examples::siliconTrenches(true).section;break;
        default:throw std::invalid_argument("unknown specimen");}
        lab_=Lab(std::move(r));resetCursor();sync();
    }
    bool canEditMask()const{
        const auto& r=lab_.reference();
        if(lab_.tick()!=0||r.width!=96||r.height!=58)return false;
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
        lab_=Lab(std::move(s));sync();return true;
    }
    void save(std::ostream& out)const{
        const bool damageHistory=std::any_of(lab_.history().begin(),lab_.history().end(),[](const HistoryEntry& e){return std::any_of(e.profile.damageBonus.begin(),e.profile.damageBonus.end(),[](auto v){return v!=0;});});
        const bool extended=id(mode_)>=legacyModeCount||!lab_.reference().damage.empty()||damageHistory||
            knobs_[id(Mode::PolishOrdinary)]!=Knobs{}||knobs_[id(Mode::PolishSelective)]!=Knobs{};
        const bool deep=deepMode(mode_)||knobs_[id(Mode::CyclicDRIE)]!=Knobs{}||knobs_[id(Mode::UnprotectedDRIE)]!=Knobs{}||knobs_[id(Mode::SmoothDRIE)]!=Knobs{};
        const unsigned version=deep?3:extended?2:1;
        out<<"SIFT_PLASMA_SESSION "<<version<<'\n'<<id(mode_)<<'\n';
        for(unsigned i=0;i<(version==3?modeCount:version==2?damageModeCount:legacyModeCount);i++){const auto& k=knobs_[i];out<<k.source<<' '<<k.bias<<' '<<k.spread<<'\n';}
        if(deepMode(mode_))processes::saveDeepEtchCursor(out,deepStyle(mode_),deepKnobs(),deepCursor_);
        lab_.save(out);
    }
    static Session load(std::istream& in,bool& legacy){
        std::string bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        std::istringstream head(bytes);std::string magic;unsigned version;
        if(!(head>>magic>>version))throw std::runtime_error("invalid session");
        Session result;
        if(magic=="SIFT_PLASMA"){
            std::istringstream raw(bytes);result.lab_=Lab::load(raw);auto c=result.lab_.controls();
            result.mode_=c.operation==Operation::Etch?Mode::ReferenceEtch:Mode::ReferenceDeposit;
            result.knobs_[id(result.mode_)]={c.source,c.bias,c.spread};result.sync();legacy=true;return result;
        }
        if(magic!="SIFT_PLASMA_SESSION"||(version!=1&&version!=2&&version!=3))throw std::runtime_error("unknown session version");
        unsigned m;if(!(head>>m)||m>=(version==1?legacyModeCount:version==2?damageModeCount:modeCount))throw std::runtime_error("invalid session mode");
        result.mode_=static_cast<Mode>(m);
        for(unsigned i=0;i<(version==1?legacyModeCount:version==2?damageModeCount:modeCount);++i){auto& k=result.knobs_[i];
            if(!(head>>k.source>>k.bias>>k.spread)||k.source>100||k.bias>100||k.spread>100)
                throw std::runtime_error("invalid session knobs");
        }
        if(deepMode(result.mode_)){
            processes::DeepEtchStyle style;processes::DeepEtchKnobs k;
            processes::loadDeepEtchCursor(head,style,k,result.deepCursor_);
            if(style!=deepStyle(result.mode_)||k!=result.deepKnobs())throw std::runtime_error("deep phase identity disagrees with session");
        }
        result.lab_=Lab::load(head);
        if(deepMode(result.mode_))result.verifyDeepHistory();
        if(result.lab_.controls()!=result.effective())throw std::runtime_error("session controls do not match retained model");
        legacy=false;return result;
    }
};
}

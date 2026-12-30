// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "model/lab.hpp"
#include "processes/etch_modes.hpp"
#include "examples/mesa_fixture.hpp"
#include <array>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace sift::plasma::app {
enum class Mode : unsigned { ReferenceEtch, CobraICP, CapacitiveRIE, CapacitivePE, ReferenceDeposit, Count };
enum class Sample : unsigned { InP, Mesa, SealedMesa };
constexpr unsigned modeCount=static_cast<unsigned>(Mode::Count);
constexpr unsigned id(Mode m) {return static_cast<unsigned>(m);}
struct Knobs {unsigned source=70,bias=75,spread=20; bool operator==(const Knobs&) const=default;};
inline bool named(Mode m){return m==Mode::CobraICP||m==Mode::CapacitiveRIE||m==Mode::CapacitivePE;}
inline bool biasEditable(Mode m){return m!=Mode::CapacitiveRIE&&m!=Mode::CapacitivePE;}
inline processes::EtchMode processMode(Mode m){
    switch(m){case Mode::CobraICP:return processes::EtchMode::CobraICP;
    case Mode::CapacitiveRIE:return processes::EtchMode::CapacitiveRIE;
    case Mode::CapacitivePE:return processes::EtchMode::CapacitivePE;
    default:throw std::invalid_argument("reference operation has no chamber topology");}
}
inline const char* shortName(Mode m){
    switch(m){case Mode::ReferenceEtch:return "Reference etch";case Mode::CobraICP:return "Cobra ICP-RIE";
    case Mode::CapacitiveRIE:return "Capacitive RIE";case Mode::CapacitivePE:return "Capacitive PE";
    case Mode::ReferenceDeposit:return "Reference film";default:return "Invalid";}
}
class Session {
    Lab lab_{examples::layeredMesa().reference};
    Mode mode_=Mode::CobraICP;
    std::array<Knobs,modeCount> knobs_{};
    processes::EtchKnobs processKnobs()const{
        const auto& k=knobs_[id(mode_)];
        return {k.source,mode_==Mode::CobraICP?std::optional<unsigned>{k.bias}:std::nullopt,k.spread};
    }
    Controls effective() const {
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
        return named(mode_)?processes::planEtch(processMode(mode_),processKnobs()).profile:referenceProfile(effective());
    }
    bool select(Mode m){if(id(m)>=modeCount)return false;mode_=m;sync();return true;}
    bool knob(unsigned i,unsigned v){
        if(i>2||v>100||(i==1&&!biasEditable(mode_)))return false;
        auto& k=knobs_[id(mode_)];
        if(i==0)k.source=v;else if(i==1)k.bias=v;else k.spread=v;
        sync();return true;
    }
    Delta step(){return named(mode_)?processes::stepEtch(lab_,processMode(mode_),processKnobs()):lab_.step();}
    std::uint64_t remaining()const{return mode_==Mode::ReferenceDeposit?lab_.filmRemaining():lab_.etchRemaining();}
    void reset(){lab_.reset();sync();}
    void sample(Sample s){
        Section r;
        switch(s){case Sample::InP:r=inpRidge();break;case Sample::Mesa:r=examples::layeredMesa().reference;break;
        case Sample::SealedMesa:r=examples::layeredMesa(true).reference;break;default:throw std::invalid_argument("unknown specimen");}
        lab_=Lab(std::move(r));sync();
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
        out<<"SIFT_PLASMA_SESSION 1\n"<<id(mode_)<<'\n';
        for(const auto& k:knobs_)out<<k.source<<' '<<k.bias<<' '<<k.spread<<'\n';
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
        if(magic!="SIFT_PLASMA_SESSION"||version!=1)throw std::runtime_error("unknown session version");
        unsigned m;if(!(head>>m)||m>=modeCount)throw std::runtime_error("invalid session mode");
        result.mode_=static_cast<Mode>(m);
        for(auto& k:result.knobs_){
            if(!(head>>k.source>>k.bias>>k.spread)||k.source>100||k.bias>100||k.spread>100)
                throw std::runtime_error("invalid session knobs");
        }
        result.lab_=Lab::load(head);
        if(result.lab_.controls()!=result.effective())throw std::runtime_error("session controls do not match retained model");
        legacy=false;return result;
    }
};
}

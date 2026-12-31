// SPDX-License-Identifier: GPL-3.0-only
#include "../etch_modes.hpp"
#include "../../examples/mesa_fixture.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>
using namespace sift::plasma;
using namespace sift::plasma::processes;
using namespace sift::plasma::examples;
namespace {
unsigned checks=0;
void check(bool result,const char* message){
    if(!result)throw std::runtime_error(message);
    ++checks;
}
template<class F> void throws(F&& f,const char* why) {
    bool fail=false;try{f();}catch(const std::invalid_argument&){fail=true;}
    check(fail,why);
}
constexpr unsigned countId(Material m){return static_cast<unsigned>(m);}
constexpr unsigned ticks=30;
constexpr std::uint64_t seed=20261230;
constexpr std::uint64_t stock=3240;
Lab run(const MesaFixture& f,EtchMode m,const EtchKnobs& k,std::uint64_t s=seed,
        std::uint64_t n=stock,unsigned steps=ticks) {
    Lab l(f.reference,s,n,500);
    for(unsigned i=0;i<steps;++i)stepEtch(l,m,k);
    return l;
}
// A diagnostic endpoint match, not a process preset. One numerical packet at
// a time preserves canonical sequential RNG/geometry and never overshoots the
// accepted-cell endpoint. Supply cost remains reported separately.
Lab matchRemoved(const MesaFixture& f,EtchMode m,const EtchKnobs& k,
                 std::uint64_t s=seed,std::uint64_t accepted=240) {
    Lab l(f.reference,s,25000,500);
    auto plan=planEtch(m,k);
    if(!l.setControls(plan.controls))throw std::logic_error("match controls");
    plan.profile.packetsPerStep=1;
    while(l.ledger().acceptedEtch<accepted && l.etchRemaining()>0)l.step(plan.profile);
    if(l.ledger().acceptedEtch!=accepted)throw std::runtime_error("matched endpoint not reached");
    return l;
}
std::string snapshot(const Lab& l){std::ostringstream s;l.save(s);return s.str();}
void dump(const std::string& label,const Lab& l,const MesaMetrics& m) {
    std::cout<<label<<": emitted="<<l.ledger().emittedEtch<<" removed="<<l.ledger().acceptedEtch
             <<" under-mask="<<m.underMaskRemoved<<" AlGaN_removed="<<m.removed[countId(Material::AlGaN)]
             <<" GaN_removed="<<m.removed[countId(Material::GaN)]
             <<" AlGaN_remaining="<<m.present[countId(Material::AlGaN)]<<" mask_changed="<<m.maskChanged
             <<" blocked="<<l.ledger().blocked<<" escaped="<<l.ledger().escaped<<" rejected="<<l.ledger().rejected;
    for(unsigned i=0;i<2;++i){
        const auto& f=m.features[i];
        std::cout<<" gap"<<i+1<<"{width="<<f.opening.end-f.opening.begin
                 <<",depth_sum="<<f.exposedDepthSum<<",max_depth="<<f.deepestRecess
                 <<",cleared_barrier_cols="<<f.clearedBarrierColumns
                 <<",removed_span_top="<<f.largestRemovedSpanByDepth.front()
                 <<",removed_span_GaN_top="<<f.largestRemovedSpanByDepth.at(6)<<"}";
    }
    std::cout<<'\n';
}
void matchLedger(const Lab& l,const MesaMetrics& m) {
    check(l.balanced(),"balanced shared Lab");
    check(m.maskChanged==0,"unchanged exact mask cells");
    check(m.removed==l.ledger().removed,"geometrical material removal equals ledger");
    check(m.present==l.section().count(),"actual remaining occupancy");
    check(l.ledger().emittedEtch==l.ledger().acceptedEtch+l.ledger().blocked+
         l.ledger().escaped+l.ledger().rejected,"each packet has exactly one outcome");
    check(l.ledger().acceptedFilm==0 && l.filmRemaining()==500,"etch modes don't consume film");
}
void renderPanel(std::ostream& out,const Section& s) {
    // Background and explicit material-only colors. No interpolated pixels,
    // artificial scalloping, or painted results. One U8 cell -> one RGB cell.
    static constexpr std::array<std::array<unsigned char,3>,material_count> colors{{
        {30,34,41},{99,109,126},{235,218,172},{100,195,210},
        {180,172,198},{84,139,204},{232,150,75},{159,169,181}
    }};
    for(auto c:s.cells) {
        const auto& rgb=colors[countId(c)];
        out.write(reinterpret_cast<const char*>(rgb.data()),3);
    }
}
void exportState(const std::filesystem::path& dir,const std::string& label,
                 const Section& section,const MesaMetrics* m=nullptr) {
    std::ofstream pic(dir/(label+".ppm"),std::ios::binary);
    pic<<"P6\n"<<section.width<<' '<<section.height<<"\n255\n";
    renderPanel(pic,section);
    if(!pic)throw std::runtime_error("could not save section image");
    if(m){
        std::ofstream table(dir/(label+"-row-spans.csv"));
        table<<"depth_cells,narrow_largest_removed_span,wide_largest_removed_span\n";
        for(unsigned i=0;i<m->features[0].largestRemovedSpanByDepth.size();++i)
            table<<i<<','<<m->features[0].largestRemovedSpanByDepth[i]<<','
                 <<m->features[1].largestRemovedSpanByDepth[i]<<'\n';
        if(!table)throw std::runtime_error("could not save measured profile");
    }
}
}
int main(int argc,char** argv)try{
    if(argc!=1 && !(argc==3&&std::string_view(argv[1])=="--out"))throw std::invalid_argument("usage: stage_b_witness [--out DIRECTORY]");
    const auto f=layeredMesa();
    const auto sealed=layeredMesa(true);
    check(f.reference.valid()&&sealed.reference.valid(),"valid fixture");
    check(f.reference.count()[countId(Material::GaN)]>0 &&
          f.reference.count()[countId(Material::AlGaN)]>0,"real distinct compound strata");

    const EtchKnobs focus{60,100,0}, broad{60,0,100};
    const EtchKnobs medium{60,75,20}, rie{60,std::nullopt,20}, pe=rie;
    const auto ip=planEtch(EtchMode::CobraICP,medium);
    auto higherSource=medium;higherSource.sourceDrive=90;
    const auto highSource=planEtch(EtchMode::CobraICP,higherSource);
    check(ip.profile==highSource.profile && ip.controls.source!=highSource.controls.source &&
          ip.controls.bias==highSource.controls.bias,"ICP source independent");
    const auto highBias=planEtch(EtchMode::CobraICP,focus), lowBias=planEtch(EtchMode::CobraICP,broad);
    check(highBias.controls.source==lowBias.controls.source &&
          highBias.profile.packetsPerStep==lowBias.profile.packetsPerStep &&
          highBias.profile.directFraction>lowBias.profile.directFraction &&
          highBias.profile.etchYield!=lowBias.profile.etchYield,"ICP bias/direction vary without supply variation");
    auto lowerBias=medium;lowerBias.independentBias=20;
    const auto lowerBiasPlan=planEtch(EtchMode::CobraICP,lowerBias);
    check(lowerBiasPlan.controls.source==ip.controls.source &&
          lowerBiasPlan.controls.spread==ip.controls.spread &&
          lowerBiasPlan.profile.directFraction<ip.profile.directFraction,
          "ICP bias-only contrast at fixed source and dispersion");
    auto highDrive=rie;highDrive.sourceDrive=90;
    const auto r1=planEtch(EtchMode::CapacitiveRIE,rie), r2=planEtch(EtchMode::CapacitiveRIE,highDrive);
    const auto pp=planEtch(EtchMode::CapacitivePE,pe);
    check(r1.controls.source!=r2.controls.source && r1.controls.bias!=r2.controls.bias &&
          r1.profile.directFraction!=r2.profile.directFraction &&
          r1.profile.etchYield!=r2.profile.etchYield,"RIE couples drive and energy");
    check(tool(EtchMode::CapacitiveRIE).topology==tool(EtchMode::CapacitivePE).topology &&
          tool(EtchMode::CapacitiveRIE).drive!=tool(EtchMode::CapacitivePE).drive &&
          pp.controls.bias==0 && pp.profile.directFraction<r1.profile.directFraction,
          "PE is alternate electrode mode, not independent bias");
    for(const auto m:{EtchMode::CobraICP,EtchMode::CapacitiveRIE,EtchMode::CapacitivePE}) {
        unsigned biasParts=0, sourceParts=0, coupledParts=0;
        ChamberRole coupledRole=ChamberRole::Envelope;
        for(const auto& part:schematic(m)){
            check(part.width>0 && part.height>0 && part.x+part.width<=100 &&
                  part.y+part.height<=100,"valid schematic display coordinates");
            biasParts+=part.drive==DriveRole::IndependentBias;
            sourceParts+=part.drive==DriveRole::Source;
            if(part.drive==DriveRole::CoupledDrive){++coupledParts;coupledRole=part.role;}
        }
        if(m==EtchMode::CobraICP)
            check(biasParts==1&&sourceParts==1&&coupledParts==0,"two independent ICP virtual drive roles");
        else check(biasParts==0&&sourceParts==0&&coupledParts==1&&
                   coupledRole==(m==EtchMode::CapacitiveRIE?ChamberRole::LowerPlate:ChamberRole::UpperPlate),
                   "selected capacitive electrode is reflected in schematic");
    }
    auto onlyBias=rie;onlyBias.independentBias=40;
    throws([&]{planEtch(EtchMode::CapacitiveRIE,onlyBias);},"reject fictitious RIE independent bias");
    throws([&]{planEtch(EtchMode::CapacitivePE,onlyBias);},"reject fictitious PE independent bias");
    throws([&]{planEtch(EtchMode::CobraICP,rie);},"reject missing ICP bias");
    auto invalid=focus;invalid.dispersion=101;
    throws([&]{planEtch(EtchMode::CobraICP,invalid);},"reject invalid dispersion");

    const auto focused=run(f,EtchMode::CobraICP,focus);
    const auto unfocused=run(f,EtchMode::CobraICP,broad);
    const auto coupled=run(f,EtchMode::CapacitiveRIE,rie);
    const auto plasma=run(f,EtchMode::CapacitivePE,pe);
    const auto a=measureMesa(f,focused.section()), b=measureMesa(f,unfocused.section()),
               c=measureMesa(f,coupled.section()), d=measureMesa(f,plasma.section());
    const std::array cases{std::pair{&focused,&a},std::pair{&unfocused,&b},
                           std::pair{&coupled,&c},std::pair{&plasma,&d}};
    for(const auto& [l,m]:cases) {
        matchLedger(*l,*m);
        check(l->ledger().emittedEtch==stock && l->etchRemaining()==0,"matched finite emitted inventory");
        check(m->removed[countId(Material::AlGaN)]>0 && m->removed[countId(Material::GaN)]>0,
              "both compound layers actually reached");
    }
    dump("ICP focused",focused,a);dump("ICP broad",unfocused,b);
    dump("RIE",coupled,c);dump("RIE-PE",plasma,d);
    check(a.underMaskRemoved==0 && b.underMaskRemoved>0,"wide low-bias paths reach beneath mask; normal paths cannot");
    check(c.underMaskRemoved>0 && d.underMaskRemoved>0,"both capacitive modes reach actual under-mask material");
    check(d.features[0].exposedDepthSum+d.features[1].exposedDepthSum <
          c.features[0].exposedDepthSum+c.features[1].exposedDepthSum,"PE is shallower at equal source exposure");
    const auto ria=matchRemoved(f,EtchMode::CapacitiveRIE,rie);
    const auto pea=matchRemoved(f,EtchMode::CapacitivePE,pe);
    const auto mr=measureMesa(f,ria.section()), mp=measureMesa(f,pea.section());
    dump("RIE matched removal",ria,mr);dump("PE matched removal",pea,mp);
    check(ria.section()!=pea.section(),"matched removal preserves distinct actual geometry");
    check(ria.ledger().acceptedEtch==pea.ledger().acceptedEtch,"accepted cell endpoint matched");
    matchLedger(ria,mr);matchLedger(pea,mp);
    check(coupled.section()!=plasma.section(),"actual RIE and PE sections distinct");
    check(a.features[0].clearedBarrierColumns>0 && a.features[1].clearedBarrierColumns>0,
          "both access openings break through AlGaN");
    check(a.present[countId(Material::AlGaN)]>0,"protected barrier remains");
    check(focused.section()!=unfocused.section(),"ICP comparison is actual changed state");

    for(const auto m:{EtchMode::CobraICP,EtchMode::CapacitiveRIE,EtchMode::CapacitivePE}){
        auto knobs=defaultKnobs(m);knobs.sourceDrive=60;
        const auto blocked=run(sealed,m,knobs);
        check(blocked.section()==sealed.reference && blocked.ledger().acceptedEtch==0 &&
              blocked.ledger().blocked+blocked.ledger().escaped==stock && blocked.balanced(),"sealed control");
        knobs.sourceDrive=0;
        const auto zero=run(f,m,knobs);
        check(zero.section()==f.reference && zero.ledger()==Ledger{} &&
              zero.etchRemaining()==stock && zero.filmRemaining()==500 && zero.balanced(),"zero-drive control");
    }
    // Actual control response with lots of available stock, not capped at equal total.
    const auto lowSupply=run(f,EtchMode::CobraICP,medium,seed,12000,4);
    const auto highSupply=run(f,EtchMode::CobraICP,higherSource,seed,12000,4);
    check(lowSupply.ledger().emittedEtch==432 && highSupply.ledger().emittedEtch==648,
          "independent ICP drive changes actual emitted stock");
    const auto coupledHi=run(f,EtchMode::CapacitiveRIE,highDrive,seed,12000,4);
    const auto weakerBias=run(f,EtchMode::CobraICP,lowerBias);
    const auto strongerBias=run(f,EtchMode::CobraICP,medium);
    check(weakerBias.ledger().emittedEtch==strongerBias.ledger().emittedEtch &&
          weakerBias.section()!=strongerBias.section(),
          "bias-only change produces different actual geometry at equal emission");

    // Shared numerical material yields make this a pure angular-law control:
    // no difference in acceptance parameters can explain the resulting shape.
    Lab angleR(f.reference,seed,stock,500),angleP(f.reference,seed,stock,500);
    angleR.setControls(r1.controls);angleP.setControls(pp.controls);
    auto equalYieldR=r1.profile,equalYieldP=pp.profile;
    equalYieldR.etchYield=equalYieldP.etchYield;
    for(unsigned i=0;i<ticks;i++){angleR.step(equalYieldR);angleP.step(equalYieldP);}
    const auto mar=measureMesa(f,angleR.section()),map=measureMesa(f,angleP.section());
    dump("RIE angular matched yield",angleR,mar);dump("PE angular matched yield",angleP,map);
    check(angleR.ledger().emittedEtch==angleP.ledger().emittedEtch &&
          angleR.section()!=angleP.section(),"angular law alone changes actual geometry");
    matchLedger(angleR,mar);matchLedger(angleP,map);

    // A distinct control changes only barrier acceptance to equal GaN's
    // illustrative value. This tests a real layer contrast, not a color swap.
    Lab materialContrast(f.reference,seed,stock,500),uniformMaterial(f.reference,seed,stock,500);
    materialContrast.setControls(highBias.controls);uniformMaterial.setControls(highBias.controls);
    auto equalLayerYield=highBias.profile;
    equalLayerYield.etchYield[countId(Material::AlGaN)]=equalLayerYield.etchYield[countId(Material::GaN)];
    for(unsigned i=0;i<7;i++){materialContrast.step(highBias.profile);uniformMaterial.step(equalLayerYield);}
    const auto ms=measureMesa(f,materialContrast.section()), mu=measureMesa(f,uniformMaterial.section());
    dump("Layer contrast",materialContrast,ms);dump("Equal layer acceptance",uniformMaterial,mu);
    check(materialContrast.ledger().emittedEtch==uniformMaterial.ledger().emittedEtch &&
          ms.present[countId(Material::AlGaN)]>mu.present[countId(Material::AlGaN)],
          "selectivity surrogate changes actual remaining barrier");
    check(ms.removed[countId(Material::GaN)]<mu.removed[countId(Material::GaN)],
          "easier barrier breakthrough exposes actual substrate sooner");
    matchLedger(materialContrast,ms);matchLedger(uniformMaterial,mu);
    check(coupledHi.ledger().emittedEtch==648&&
          coupledHi.history().front().profile.directFraction==r2.profile.directFraction,
          "coupled drive changes actual stock with new profile");
    // Deterministic same-source repeat and another seed; avoid calibrating exact
    // numerical outcomes to real-world process rates.
    check(snapshot(run(f,EtchMode::CapacitivePE,pe))==snapshot(plasma),"same seed deterministic");
    for(auto s:{11ULL,97ULL,602ULL}) {
        auto mm=measureMesa(f,run(f,EtchMode::CobraICP,focus,s).section());
        auto nn=measureMesa(f,run(f,EtchMode::CobraICP,broad,s).section());
        auto rr=measureMesa(f,run(f,EtchMode::CapacitiveRIE,rie,s).section());
        auto ee=measureMesa(f,run(f,EtchMode::CapacitivePE,pe,s).section());
        check(mm.underMaskRemoved==0 && nn.underMaskRemoved>0,"independent-seed ICP contrast");
        check(ee.features[0].exposedDepthSum+ee.features[1].exposedDepthSum <
              rr.features[0].exposedDepthSum+rr.features[1].exposedDepthSum,"independent-seed PE exposure contrast");
        const auto er=matchRemoved(f,EtchMode::CapacitiveRIE,rie,s);
        const auto ep=matchRemoved(f,EtchMode::CapacitivePE,pe,s);
        auto emr=measureMesa(f,er.section()), emp=measureMesa(f,ep.section());
        std::cout<<"endpoint seed "<<s<<" under-mask RIE="<<emr.underMaskRemoved<<" PE="<<emp.underMaskRemoved<<'\n';
        check(emp.underMaskRemoved>0 && emr.underMaskRemoved>0,"independent-seed matched endpoints actual under-mask");
    }
    // Same sample and persistent RNG through changing process mode.
    Lab changing(f.reference,seed,stock,500);
    for(unsigned i=0;i<10;++i)stepEtch(changing,EtchMode::CobraICP,focus);
    const auto previous=changing.section();const auto saved=snapshot(changing);
    std::istringstream in(saved);auto reopened=Lab::load(in);
    check(reopened.section()==previous && reopened.ledger()==changing.ledger(),"saved material state");
    for(unsigned i=0;i<20;++i){stepEtch(changing,EtchMode::CapacitivePE,pe);stepEtch(reopened,EtchMode::CapacitivePE,pe);}
    check(snapshot(changing)==snapshot(reopened),"exact save/reopen continuation on switched process");
    check(changing.section()!=previous && changing.section()!=f.reference,"mode switch evolves existing specimen");
    check(changing.history().at(9).profile==highBias.profile &&
          changing.history().at(10).profile==pp.profile,"history records actual process transition");
    check(changing.balanced(),"combined process remains balanced");
    changing.reset();check(changing.section()==f.reference && changing.ledger()==Ledger{} &&
                          changing.history().empty(),"reset restores both starting geometry and inventories");
    // Metrics reject deposited sample rather than reporting stale removal.
    auto invalidSection=f.reference;invalidSection.cells.front()=Material::Film;
    throws([&]{measureMesa(f,invalidSection);},"etch-only metrics reject material added");

    std::cout<<"Stage B verified "<<checks<<" checks, seed="<<seed<<", matched emitted stock="<<stock
             <<". Numerical cells/packets only, not process calibration.\n";
    if(argc==3){
        const std::filesystem::path dir(argv[2]);std::filesystem::create_directories(dir);
        exportState(dir,"original",f.reference);
        exportState(dir,"icp-focused",focused.section(),&a);
        exportState(dir,"icp-broad",unfocused.section(),&b);
        exportState(dir,"rie",coupled.section(),&c);
        exportState(dir,"rie-pe",plasma.section(),&d);
        exportState(dir,"rie-matched-removal",ria.section(),&mr);
        exportState(dir,"pe-matched-removal",pea.section(),&mp);
        exportState(dir,"rie-angular-only",angleR.section(),&mar);
        exportState(dir,"pe-angular-only",angleP.section(),&map);
        exportState(dir,"barrier-contrast",materialContrast.section(),&ms);
        exportState(dir,"uniform-layer-control",uniformMaterial.section(),&mu);
    }
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

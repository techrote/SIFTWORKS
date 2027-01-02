// SPDX-License-Identifier: GPL-3.0-only
#include "../workflow_readout.hpp"
#include "../etch_modes.hpp"
#include "../deposition.hpp"
#include "../../app/surface_transaction.hpp"
#include "../../app/field_setup.hpp"
#include "../../examples/mesa_fixture.hpp"
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
constexpr unsigned id(Material m){return static_cast<unsigned>(m);}
constexpr unsigned d(FaceDirection f){return static_cast<unsigned>(f);}
using T=std::pair<std::uint64_t,std::uint64_t>;
T sumFaces(const WorkflowReadout& r,FaceDirection f){
    T out{};
    for(const auto& m:r.interfaces){out.first+=m[d(f)].exposed;out.second+=m[d(f)].coated;}
    return out;
}
template<class Fn> void rejects(Fn fn,const char* why){
    bool rejected=false;try{fn();}catch(const std::invalid_argument&){rejected=true;}
    check(rejected,why);
}
std::string snapshot(const Lab& lab){std::ostringstream out;lab.save(out);return out.str();}
Lab reopen(const std::string& bytes){std::istringstream in(bytes);return Lab::load(in);}
std::uint64_t total(const Counts& c){return std::accumulate(c.begin(),c.end(),std::uint64_t{});}
void ledgerProof(const Lab& l,const std::vector<WorkflowReadout>& r){
    Counts gone{},present{};std::uint64_t newFilm=0;
    for(const auto& row:r){
        for(unsigned m=0;m<material_count;++m){gone[m]+=row.removed[m];present[m]+=row.present[m];}
        newFilm+=row.newFilm;check(!row.unreachableFilm,"sealed film must not be silently credited");
        const auto& o=row.origins;
        check(o.removedStillEmpty+o.removedRefilled==total(row.removed),"partition removed sites");
        check(o.removedRefilled+o.originalOpenFilm+o.originalEnclosedFilm==row.newFilm,"partition added film");
        check(o.newlyOpenedFilm<=o.originalEnclosedOpened&&o.newlyOpenedFilm==o.originalEnclosedFilm,"film in formerly enclosed sites required opening");
        for(const auto& m:row.interfaces)for(const auto& f:m)check(f.coated<=f.exposed,"coverage denominator");
    }
    check(gone==l.ledger().removed,"regional removal census equals actual material ledger");
    check(present==l.section().count(),"regional occupancy census equals actual specimen");
    check(newFilm==l.ledger().added[id(Material::Film)],"regional film census equals actual ledger");
    check(l.balanced(),"workflow ledger balances");
}
void artificialControls(){
    // A pocket behind a continuous mask is closed. Only orthogonal top
    // access qualifies; deliberately malformed coating is observed, not credited.
    Section start{5,5,"grid readout controls",std::vector<Material>(25,Material::Empty)};
    auto put=[](Section& s,int x,int y,Material m){s.cells[y*s.width+x]=m;};
    for(int x=0;x<5;++x)put(start,x,3,Material::GaN);
    put(start,2,3,Material::AlGaN);
    put(start,0,1,Material::Mask);put(start,1,1,Material::Mask);
    put(start,2,1,Material::Mask);put(start,2,2,Material::Mask);
    put(start,0,2,Material::Mask); // (1,2) enclosed
    auto etched=start;
    put(etched,3,3,Material::Empty);
    auto coated=etched;
    put(coated,3,2,Material::Film); // diagonal from AlGaN only, no contact
    put(coated,3,3,Material::Film); // side contact to BOTH solid neighbours
    put(coated,1,2,Material::Film); // deliberately inaccessible, not real output
    const std::array<FeatureWindow,2> windows={FeatureWindow{0,3},FeatureWindow{3,5}};
    auto r=measureWorkflow(start,etched,coated,windows);
    check(r[0].unreachableFilm==1,"closed pocket not reachable");
    check(r[1].unreachableFilm==0,"open coating locations accessible");
    check(r[0].origins==FilmOrigins{0,0,0,1,3,0},"injected sealed film distinct from newly opened lower pocket");
    check(r[1].origins==FilmOrigins{0,1,1,0,2,0},"refill distinct from original open void");
    // Remove the fictional solid beside a second enclosed void. The removal
    // coordinate is outside the observation window, so a clipped flood fails.
    Section original{5,4,"remote opening control",std::vector<Material>(20,Material::GaN)};
    put(original,0,0,Material::Empty);put(original,0,1,Material::Empty);
    put(original,2,1,Material::Empty);put(original,3,1,Material::Empty);
    auto e=original;put(e,1,1,Material::Empty);
    auto f=e;put(f,2,1,Material::Film);
    auto pocket=measureWorkflow(original,e,f,std::array<FeatureWindow,1>{{{2,4}}});
    check(pocket[0].origins==FilmOrigins{0,0,0,1,2,1}&&pocket[0].unreachableFilm==0,"whole-grid remote opening credit");
    auto sealed=measureWorkflow(original,original,original,std::array<FeatureWindow,1>{{{2,4}}});
    check(sealed[0].origins==FilmOrigins{},"sealed contrast with no removal or film");
    check(r[1].removed[id(Material::GaN)]==1 && r[1].deepestRemovedCell==1,"actual etched coordinate counted");
    check(r[0].interfaces[id(Material::AlGaN)][d(FaceDirection::Up)].exposed==0,"mask above retained layer not exposed");
    check(r[0].interfaces[id(Material::AlGaN)][d(FaceDirection::Side)]==FaceCoverage{1,1},"only true exposed orthogonal side face coated");
    check(r[1].interfaces[id(Material::GaN)][d(FaceDirection::Side)].coated>=1,"adjacent film can coat face across region");
    check(r[0].interfaces[id(Material::GaN)][d(FaceDirection::Up)].coated==0,"sealed film not counted as contact coverage");
    auto damaged=start;damaged.damage.assign(25,0);damaged.damage[3*5+4]=7;
    auto ed=etched;ed.damage=damaged.damage;
    auto cd=coated;cd.damage=ed.damage;cd.damage[3*5+4]=6;
    rejects([&]{measureWorkflow(damaged,ed,cd,windows);},"severity mutation rejected");
    const std::array<FeatureWindow,2> overlap={FeatureWindow{0,3},FeatureWindow{2,5}};
    rejects([&]{measureWorkflow(start,etched,coated,overlap);},"overlap rejected");
    auto bad=coated;put(bad,4,3,Material::Film);
    rejects([&]{measureWorkflow(start,etched,bad,windows);},"repainted substrate rejected");
    auto wrong=etched;put(wrong,0,1,Material::Empty);
    rejects([&]{measureWorkflow(start,wrong,wrong,windows);},"mask removal rejected");
}
void compare(const Section& start,const std::array<FeatureWindow,2>& windows,std::uint64_t seed,const char* label){
    Lab base(start,seed);
    auto plan=planEtch(EtchMode::CobraICP,defaultKnobs(EtchMode::CobraICP));
    check(base.setControls(plan.controls),"set named etch controls");
    // Same authored chamber field and etch history for BOTH coating arms.
    FieldSpec spec;spec.family=FieldFamily::DirectedSpot;spec.sourceX=-5;spec.sinkX=5;spec.sinkWeight=60;
    const auto columns=app::projectField(sampleField(spec),start.width);
    for(unsigned t=0;t<18;++t)base.step(plan.profile,&columns);
    const auto etchCheckpoint=base.section();check(base.balanced()&&base.ledger().acceptedEtch>0,"actual etch before coating");
    const auto frozen=snapshot(base);
    auto cycle=reopen(frozen),continuous=reopen(frozen);
    check(cycle.section()==continuous.section()&&cycle.ledger()==continuous.ledger(),"matched checkpoint");
    app::SurfaceTransaction tx(cycle,512,512);
    // Saturate the frozen accessible cells, using finite synthetic budgets.
    tx.doseEnd(400);tx.purge();tx.doseEnd(400);tx.purge();
    const auto deposit=tx.commit(cycle);
    check(deposit.deposited>0&&cycle.surfaceCycles()==1,"actual canonical atomic coating");
    const auto cplan=continuousDepositionPlan(ContinuousDeposition::ParallelPlate,100);
    check(continuous.setControls(cplan.controls),"select continuous coating");
    auto unit=cplan.profile;unit.packetsPerStep=1;
    while(continuous.ledger().acceptedFilm<deposit.deposited && continuous.filmRemaining()){
        check(continuous.step(unit).emitted==1,"one-packet diagnostic endpoint");
    }
    check(continuous.ledger().acceptedFilm==deposit.deposited,"equal accepted film endpoints reached");
    const auto a=measureWorkflow(start,etchCheckpoint,cycle.section(),windows);
    const auto b=measureWorkflow(start,etchCheckpoint,continuous.section(),windows);
    ledgerProof(cycle,a);ledgerProof(continuous,b);
    auto sumOrigins=[](const std::vector<WorkflowReadout>& rows){
        FilmOrigins o;
        for(auto& r:rows){o.removedStillEmpty+=r.origins.removedStillEmpty;o.removedRefilled+=r.origins.removedRefilled;
            o.originalOpenFilm+=r.origins.originalOpenFilm;o.originalEnclosedFilm+=r.origins.originalEnclosedFilm;}
        return o;
    };
    auto oa=sumOrigins(a),ob=sumOrigins(b);
    check(oa.removedRefilled>0&&ob.removedRefilled>0,"actual refill in both canonical arms");
    check(oa.removedStillEmpty>0&&ob.removedStillEmpty>0,"actual retained recess in both arms");
    std::cout<<"Grid origins matched film: refilled "<<oa.removedRefilled<<"/"<<ob.removedRefilled
             <<" original open "<<oa.originalOpenFilm<<"/"<<ob.originalOpenFilm
             <<" removed still empty "<<oa.removedStillEmpty<<"/"<<ob.removedStillEmpty<<"\n";
    check(cycle.section()!=continuous.section(),"different actual coated geometries");
    std::cout<<label<<" seed "<<seed<<" matched accepted Film "<<deposit.deposited
        <<" cyclic A/B emitted "<<tx.cycle().ledgerA().emitted<<"/"<<deposit.emitted
        <<" continuous emitted "<<continuous.ledger().emittedFilm<<"\n";
    check(snapshot(reopen(snapshot(cycle)))==snapshot(cycle),"actual cycle exact save/reopen");
    check(snapshot(reopen(snapshot(continuous)))==snapshot(continuous),"actual continuous exact save/reopen");
    for(unsigned i=0;i<a.size();++i){
        check(a[i].removed==b[i].removed,"same actual substrate history");
        for(unsigned m=0;m<material_count;++m)for(unsigned j=0;j<3;++j)
            check(a[i].interfaces[m][j].exposed==b[i].interfaces[m][j].exposed,"same frozen denominator");
        const auto as=sumFaces(a[i],FaceDirection::Side),bs=sumFaces(b[i],FaceDirection::Side);
        const auto au=sumFaces(a[i],FaceDirection::Up),bu=sumFaces(b[i],FaceDirection::Up);
        std::cout<<label<<" seed "<<seed<<" region "<<i<<" etch "<<total(a[i].removed)
            <<" AlGaN "<<a[i].removed[id(Material::AlGaN)]<<" GaN "<<a[i].removed[id(Material::GaN)]
            <<" InP "<<a[i].removed[id(Material::InP)]<<" recess "<<a[i].deepestRemovedCell
            <<" film "<<a[i].newFilm<<"/"<<b[i].newFilm
            <<" side "<<as.second<<"/"<<bs.second<<"/"<<as.first
            <<" up "<<au.second<<"/"<<bu.second<<"/"<<au.first<<"\n";
    }
    check(cycle.ledger().removed==base.ledger().removed && continuous.ledger().removed==base.ledger().removed,
        "coat stage cannot change previous removal ledger");
    auto noSource=reopen(frozen);auto zero=continuousDepositionPlan(ContinuousDeposition::ParallelPlate,0);
    check(noSource.setControls(zero.controls),"select source-off control");
    check(noSource.step(zero.profile).emitted==0&&noSource.section()==etchCheckpoint,"source-off keeps real etched geometry");
    auto off=measureWorkflow(start,etchCheckpoint,noSource.section(),windows);
    for(auto& r:off){
        for(auto& m:r.interfaces)for(auto f:m)check(f.coated==0,"zero source has no coated faces");
        check(r.origins.removedStillEmpty==total(r.removed)&&r.origins.removedRefilled==0&&
              r.origins.originalOpenFilm==0&&r.origins.originalEnclosedFilm==0,"source off preserves all removed voids");
    }
}
}
int main(){
try{
    artificialControls();
    const auto mesa=examples::layeredMesa();
    const std::array<FeatureWindow,2> windows={FeatureWindow{0,42},FeatureWindow{42,96}};
    for(auto seed:{20261230u,42u,314u}){
        compare(mesa.reference,windows,seed,"GaN/AlGaN");
        compare(inpRidge(),windows,seed,"InP");
    }
    std::cout<<"Stage H/I workflow readout PASS "<<checks<<" checks\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}

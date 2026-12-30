// SPDX-License-Identifier: GPL-3.0-only
#include "../deposition.hpp"
#include "../../examples/coating_fixture.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <vector>
using namespace sift::plasma;
using namespace sift::plasma::processes;
using namespace sift::plasma::examples;
namespace {
unsigned checks=0;
void need(bool b,const char* m){
    ++checks;if(!b)throw std::runtime_error(m);
}
template<class F>void rejects(F&& f,const char* m){
    bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}need(rejected,m);
}
void checkDose(const SurfaceDose& d){need(d.emitted==d.accepted+d.unused,"dose accounting");}
void emit(const Section& s,const std::filesystem::path& out){
    if(out.empty())return;
    std::filesystem::create_directories(out.parent_path());
    std::ofstream o(out,std::ios::binary);o<<"P6\n"<<s.width<<" "<<s.height<<"\n255\n";
    for(const auto m:s.cells){
        const unsigned char rgb[3]={static_cast<unsigned char>(m==Material::Film?240:m==Material::GaN?94:20),
            static_cast<unsigned char>(m==Material::Film?156:m==Material::GaN?117:26),
            static_cast<unsigned char>(m==Material::Film?40:m==Material::GaN?145:34)};
        o.write(reinterpret_cast<const char*>(rgb),3);
    }
    need(bool(o),"image written");
}
void print(const char* label,const FilmRegions& m){
    std::cout<<label<<" film="<<m.total<<" upper="<<m.upper<<" wall="<<m.wall<<" floor="<<m.floor<<" closed="<<m.enclosed<<'\n';
}
Section complete(SurfaceCycle& c,std::uint64_t a,std::uint64_t b){
    checkDose(c.dose(a));c.endDose();c.purge();
    checkDose(c.dose(b));c.endDose();c.purge();
    return c.materialize(c.start());
}
}
int main(int argc,char** argv){
    try{
        const std::filesystem::path out=argc==2?argv[1]:"";
        auto image=[&](const Section& s,const char* name){if(!out.empty())emit(s,out/name);};
        const auto start=coatingTopography();
        need(start.valid(),"fixture valid");
        image(start,"00-start.ppm");
        const auto p=continuousDepositionPlan(ContinuousDeposition::ParallelPlate,100);
        const auto i=continuousDepositionPlan(ContinuousDeposition::InductiveRemote,100);
        need(p.controls==i.controls && p.profile.directFraction!=i.profile.directFraction,"distinct angular proxy");
        need(p.profile.depositYield==i.profile.depositYield && p.profile.packetsPerStep==i.profile.packetsPerStep,"matched supply/yield");
        rejects([]{(void)continuousDepositionPlan(ContinuousDeposition::ParallelPlate,101);},"invalid activity");
        rejects([]{(void)continuousDepositionPlan(static_cast<ContinuousDeposition>(99),100);},"invalid mode");
        for(auto seed:{20261230ULL,42ULL,314ULL}){
            Lab a(start,seed,6000,6000),b(start,seed,6000,6000);
            for(unsigned n=0;n<16;++n){
                const auto ad=stepContinuousDeposition(a,ContinuousDeposition::ParallelPlate,100);
                const auto bd=stepContinuousDeposition(b,ContinuousDeposition::InductiveRemote,100);
                need(ad.emitted==bd.emitted,"equal emissions");
                need(ad.emitted==ad.deposited+ad.escaped+ad.rejected+ad.blocked,"A accounting");
                need(bd.emitted==bd.deposited+bd.escaped+bd.rejected+bd.blocked,"B accounting");
                need(a.balanced()&&b.balanced(),"canonical ledger");
            }
            const auto ar=measureCoating(start,a.section()),br=measureCoating(start,b.section());
            print("parallel",ar);print("remote",br);
            need(ar.total&&br.total&&a.section()!=b.section(),"real distinct films");
            need(ar.enclosed==0&&br.enclosed==0,"sealed void unreachable");
            need(a.ledger().acceptedFilm==ar.total&&b.ledger().acceptedFilm==br.total,"actual film counts");
            need(a.etchRemaining()==6000&&b.etchRemaining()==6000,"etch stock unchanged");
            const auto before=a.section();
            const auto delta=stepContinuousDeposition(a,ContinuousDeposition::ParallelPlate,0);
            need(!delta.emitted&&a.section()==before,"source off");
            std::stringstream saved; b.save(saved);
            auto reopened=Lab::load(saved);
            need(reopened.section()==b.section()&&reopened.ledger()==b.ledger(),"canonical resume");
            (void)stepContinuousDeposition(b,ContinuousDeposition::ParallelPlate,80);
            (void)stepContinuousDeposition(reopened,ContinuousDeposition::ParallelPlate,80);
            need(reopened.section()==b.section()&&reopened.ledger()==b.ledger(),"same sample mode switch resume");
            if(seed==20261230ULL){image(a.section(),"01-parallel.ppm");image(b.section(),"02-remote-plus-switch.ppm");}
            // Match accepted Film additions, not merely emission. One-packet
            // numerical diagnostic avoids overshooting the chosen endpoint.
            Lab equalA(start,seed,8000,8000),equalB(start,seed,8000,8000);
            auto runEqual=[&](Lab& lab,DepositionPlan plan){
                plan.profile.packetsPerStep=1;
                need(lab.setControls(plan.controls),"equal endpoint controls");
                unsigned n=0;
                while(lab.ledger().acceptedFilm<400 && n++<8000) lab.step(plan.profile);
                need(lab.balanced()&&lab.ledger().acceptedFilm==400,"matched film endpoint");
            };
            runEqual(equalA,p);runEqual(equalB,i);
            const auto emA=measureCoating(start,equalA.section()),emB=measureCoating(start,equalB.section());
            print("equal parallel",emA); print("equal remote",emB);
            need(emA.total==400&&emB.total==400&&equalA.section()!=equalB.section(),"equal film distinct geometry");
            need(emA.enclosed==0&&emB.enclosed==0,"equal endpoint sealed control");
            std::cout<<"equal film emissions="<<equalA.ledger().emittedFilm<<"/"<<equalB.ledger().emittedFilm<<'\n';
            // Existing canonical etch law actually sees and removes deposited Film.
            auto clear=SourceProfile{};clear.etchYield.fill(0);
            clear.etchYield[static_cast<unsigned>(Material::Film)]=100;
            clear.directFraction=100;clear.directSpread=0;clear.neutralSpread=0;
            need(equalA.setControls({Operation::Etch,100,100,0}),"etch controls");
            unsigned removed=0;
            for(unsigned n=0;n<4;++n)removed+=static_cast<unsigned>(equalA.step(clear).etched);
            const auto cleared=measureCoating(start,equalA.section());
            need(removed>0&&cleared.total==400-removed&&equalA.balanced(),"film physically removable, substrate unchanged");
            if(seed==20261230ULL){image(equalB.section(),"02-equal-remote.ppm");image(equalA.section(),"06-equal-film-etched.ppm");}
        }
        constexpr unsigned all=std::numeric_limits<unsigned>::max();
        SurfaceCycle full(start,all,all,20000,20000);
        const auto sites=full.sites().size();
        need(sites>0 && full.accessibleA()==sites&&full.accessibleB()==sites,"reachable site list");
        need(full.phase()==SurfacePhase::DoseA,"initial phase");
        rejects([&]{full.purge();},"cannot purge before dose ended");
        rejects([&]{(void)full.materialize(start);},"cannot materialize unfinished cycle");
        const auto a1=full.dose(10000),a2=full.dose(10000);
        checkDose(a1);checkDose(a2);
        need(a1.accepted==sites&&a2.accepted==0&&a2.unused==10000,"A saturation");
        need(full.converted()==0,"A is activation not film");
        full.endDose();
        rejects([&]{(void)full.dose(1);},"dose blocked during purge");
        full.purge(); const auto b1=full.dose(10000),b2=full.dose(10000);
        checkDose(b1);checkDose(b2);need(b1.accepted==sites&&b2.accepted==0,"B saturation");
        full.endDose();full.purge();need(full.productiveCycle(),"complete productive cycle");
        const auto indexes=full.proposedFilmCells();
        auto sorted=indexes;std::sort(sorted.begin(),sorted.end());
        need(std::adjacent_find(sorted.begin(),sorted.end())==sorted.end(),"unique sites");
        const auto film=full.materialize(start);need(film.valid(),"proposal valid");
        const auto fm=measureCoating(start,film);print("full surface cycle",fm);
        need(fm.total==sites&&fm.enclosed==0&&fm.floor>0&&fm.wall>0,"actual accessible wall/floor film only");
        for(const auto idx:indexes){
            need(start.cells[idx]==Material::Empty&&film.cells[idx]==Material::Film,"actual changed cell");
        }
        rejects([&]{(void)full.materialize(film);},"reject wrong geometry/mismatched start");
        rejects([&]{(void)full.dose(10);},"finished cycle cannot dose again");
        need(full.ledgerA().emitted==full.ledgerA().accepted+full.ledgerA().unused&&
             full.ledgerB().emitted==full.ledgerB().accepted+full.ledgerB().unused,"both reservoirs balance");
        image(film,"03-open-saturated.ppm");
        SurfaceCycle minimal(start,all,all,sites,sites);
        need(complete(minimal,sites,sites)==film,"saturation invariant under excess");
        SurfaceCycle partial(start,all,all,sites,sites);
        need(partial.dose(sites/2).accepted==sites/2,"partial A dose");
        checkDose(partial.dose(sites-sites/2));partial.endDose();partial.purge();
        checkDose(partial.dose(sites/3));checkDose(partial.dose(sites-sites/3));partial.endDose();partial.purge();
        need(partial.materialize(start)==film,"split dose equivalent");
        SurfaceCycle starved(start,all,all,5,2000);
        const auto st=complete(starved,2000,2000);
        need(measureCoating(start,st).total==5&&starved.remainingA()==0&&starved.ledgerB().accepted==5,"finite adsorption stock caps reaction");
        SurfaceCycle noA(start,all,all,0,2000);
        need(complete(noA,2000,2000)==start&&!noA.productiveCycle(),"no A no film");
        SurfaceCycle noB(start,all,all,2000,0);
        need(complete(noB,2000,2000)==start&&!noB.productiveCycle(),"no B no film");
        SurfaceCycle shortB(start,all,all,2000,7);
        need(measureCoating(start,complete(shortB,2000,2000)).total==7&&shortB.remainingB()==0,"finite conversion stock caps reaction");
        Section noSolid{8,8,"empty section",std::vector<Material>(64,Material::Empty)};
        SurfaceCycle empty(noSolid,all,all,10,10);
        need(empty.sites().empty()&&complete(empty,10,10)==noSolid&&!empty.productiveCycle(),"free-space without substrate cannot grow");
        auto sealed=start;
        for(int x=0;x<sealed.width;++x)sealed.cells[x]=Material::Mask;
        SurfaceCycle lid(sealed,all,all,10000,10000);
        need(lid.sites().empty()&&complete(lid,10000,10000)==sealed,"entire section sealed from top");

        SurfaceCycle limitedA(start,18,all,20000,20000);
        const auto la=complete(limitedA,20000,20000);const auto lar=measureCoating(start,la);print("limited A",lar);
        SurfaceCycle limitedB(start,all,18,20000,20000);
        const auto lb=complete(limitedB,20000,20000);const auto lbr=measureCoating(start,lb);print("limited B",lbr);
        need(la==lb&&lar.total<fm.total&&lar.floor<fm.floor,"access-limited half-reaction reduces deep coverage");
        image(la,"04-limited.ppm");
        // New cycle starts only from committed geometry, derives new distinct sites.
        SurfaceCycle next(film,all,all,20000,20000);
        const auto thicker=complete(next,20000,20000);
        const auto tm=measureCoating(start,thicker);print("second surface cycle",tm);
        need(tm.total==fm.total+next.converted()&&tm.total>fm.total,"genuine multi-cycle accumulation");
        need(tm.enclosed==0,"closed void remains uncoated");
        image(thicker,"05-second-cycle.ppm");
        std::cout<<"Stage E checks="<<checks<<" native qualitative continuous films and staged saturation witness PASS\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<" checks="<<checks<<'\n';return 1;}
}

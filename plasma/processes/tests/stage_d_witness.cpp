// SPDX-License-Identifier: GPL-3.0-only
#include "../../examples/silicon_trench.hpp"
#include "../drie.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::examples;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
constexpr unsigned Si=static_cast<unsigned>(Material::Si),Mask=static_cast<unsigned>(Material::Mask),Film=static_cast<unsigned>(Material::Film);
void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);++checks;}
std::string snapshot(const Lab& lab){std::ostringstream o;lab.save(o);return o.str();}
void invariant(const TrenchFixture& f,const Lab& lab){
    require(lab.balanced()&&lab.section().valid(),"canonical conservation");
    const auto m=measureTrenches(f,lab.section());const auto& l=lab.ledger();
    require(m.siRemoved==l.removed[Si]&&l.removed[Mask]==0&&m.maskLost==0,"Si/mask inventory");
    require(m.retainedFilm+l.removed[Film]==l.added[Film],"retained and cleared film inventory");
    require(m.feature[0].removed+m.feature[1].removed==m.siRemoved,"two ROIs cover silicon changes");
}
void image(const std::filesystem::path& path,const Section& s){
    std::ofstream out(path,std::ios::binary);out<<"P6\n"<<s.width<<" "<<s.height<<"\n255\n";
    for(auto m:s.cells){
        unsigned char rgb[3]={15,24,34};
        if(m==Material::Si){rgb[0]=110;rgb[1]=144;rgb[2]=170;}
        if(m==Material::Mask){rgb[0]=220;rgb[1]=225;rgb[2]=198;}
        if(m==Material::Film){rgb[0]=245;rgb[1]=153;rgb[2]=51;}
        out.write(reinterpret_cast<const char*>(rgb),3);
    }
    if(!out)throw std::runtime_error("PPM capture");
}
void describe(const char* name,std::uint64_t seed,const TrenchFixture& f,const Lab& lab){
    auto m=measureTrenches(f,lab.section());auto& l=lab.ledger();
    std::cout<<name<<" seed="<<seed<<" Si="<<m.siRemoved<<" retainedFilm="<<m.retainedFilm
        <<" sideFilm="<<m.sidewallFilm<<" floorFilm="<<m.floorFilm<<" emittedEtch="<<l.emittedEtch<<" emittedFilm="<<l.emittedFilm
        <<" under="<<(m.feature[0].underMaskRemoved+m.feature[1].underMaskRemoved)
        <<" depth="<<m.feature[0].depth<<'/'<<m.feature[1].depth
        <<" maxWidth="<<m.feature[0].maximumWidth<<'/'<<m.feature[1].maximumWidth
        <<" edgeTurns="<<m.feature[0].edgeTurns<<'/'<<m.feature[1].edgeTurns<<"\n";
}
Lab matched(const TrenchFixture& f,std::uint64_t seed,DeepEtchStyle style,const DeepEtchKnobs& k,unsigned target){
    Lab l(f.section,seed,120000,120000);auto p=deepEtchPlan(style,DeepEtchPhase::Continuous,k);
    p.profile.packetsPerStep=1; // exact accepted-cell endpoint for a diagnostic comparator; not a recipe.
    require(l.setControls(p.controls),"set matched comparator");
    for(unsigned i=0;l.ledger().removed[Si]<target&&i<30000;++i)l.step(p.profile);
    require(l.ledger().removed[Si]==target,"matched actual silicon removal endpoint");
    invariant(f,l);return l;
}
unsigned under(const TrenchMetrics& m){return m.feature[0].underMaskRemoved+m.feature[1].underMaskRemoved;}
}
int main(int argc,char** argv){
 try{
    std::filesystem::path dir;
    if(argc==3&&std::string(argv[1])=="--out"){dir=argv[2];std::filesystem::create_directories(dir);}
    else if(argc!=1)throw std::invalid_argument("usage: stage-d-check [--out directory]");
    const auto f=siliconTrenches();DeepEtchKnobs k;
    require(f.section.valid()&&f.openings[0].width()!=f.openings[1].width(),"nonidentical openings");
    if(!dir.empty())image(dir/"00-start.ppm",f.section);
    unsigned lessLateral=0;
    for(auto seed:{20261230ull,42ull,314ull}){
        Lab cyc(f.section,seed,120000,120000);auto c=initialDeepEtchCursor(DeepEtchStyle::Cyclic);
        unsigned sideRetentionWitnesses=0,filmConsumed=0,directionalRetentionWitnesses=0;
        TrenchMetrics coatBoundary{};
        for(unsigned i=0;i<4*(k.coatTicks+k.clearTicks+k.removeTicks);++i){
            auto old=c;auto before=measureTrenches(f,cyc.section());
            auto d=stepDeepEtch(cyc,DeepEtchStyle::Cyclic,k,c);auto after=measureTrenches(f,cyc.section());
            invariant(f,cyc);require(d.emitted>0,"phase packets");
            if(old.phase==DeepEtchPhase::Coat){
                require(d.etched==0&&after.siRemoved==before.siRemoved&&after.retainedFilm==before.retainedFilm+d.deposited,"coating changes real material only");
                if(old.phase!=c.phase)coatBoundary=after;
            }
            if(old.phase==DeepEtchPhase::Clear){
                require(d.deposited==0&&after.siRemoved==before.siRemoved&&before.retainedFilm==after.retainedFilm+d.etched,"film-only clearing");
                filmConsumed+=unsigned(d.etched);
                if(old.phase!=c.phase&&after.sidewallFilm>0){
                    ++sideRetentionWitnesses;
                    if(coatBoundary.floorFilm&&coatBoundary.sidewallFilm&&
                       after.sidewallFilm*coatBoundary.floorFilm>after.floorFilm*coatBoundary.sidewallFilm)
                       ++directionalRetentionWitnesses;
                }
            }
            if(old.phase==DeepEtchPhase::Remove)
                require(d.deposited==0&&after.retainedFilm==before.retainedFilm&&after.siRemoved==before.siRemoved+d.etched,"etch respects retained film");
            if(seed==20261230ull&&old.phase!=c.phase){
                std::cout<<"boundary phase="<<static_cast<unsigned>(old.phase)<<" cycle="<<c.completedCycles<<" tick="<<cyc.tick()<<" Si="<<after.siRemoved<<" film="<<after.retainedFilm<<" sideFilm="<<after.sidewallFilm<<" floorFilm="<<after.floorFilm<<"\n";
                if(!dir.empty())image(dir/(std::to_string(cyc.tick())+"-phase-"+std::to_string(static_cast<unsigned>(old.phase))+".ppm"),cyc.section());
            }
        }
        require(c.completedCycles==4&&c.phase==DeepEtchPhase::Coat&&c.phaseTick==0,"cycle progression");
        require(filmConsumed>0&&sideRetentionWitnesses>0,"actual residual sidewall film after clearing");
        require(directionalRetentionWitnesses>0,"at least one actual clearing boundary preferentially retains sidewall film");
        auto cm=measureTrenches(f,cyc.section());require(cm.siRemoved>0&&cm.feature[0].depth>0&&cm.feature[1].depth>0&&cm.retainedFilm>0,"both trenches evolve, real residual film");
        require(cm.feature[0].edgeTurns+cm.feature[1].edgeTurns>0,"actual jagged width evolution proxy");
        auto raw=matched(f,seed,DeepEtchStyle::Unprotected,k,cm.siRemoved);
        auto smooth=matched(f,seed,DeepEtchStyle::SmoothReference,k,cm.siRemoved);
        auto rm=measureTrenches(f,raw.section()),sm=measureTrenches(f,smooth.section());
        require(rm.retainedFilm==0&&sm.retainedFilm==0,"uncoated comparators remain uncoated");
        require(under(sm)==0&&sm.feature[0].edgeTurns+sm.feature[1].edgeTurns==0,"perfectly vertical ray ideal smooth comparator");
        require(cyc.section()!=raw.section()&&cyc.section()!=smooth.section(),"genuinely distinct geometry");
        if(under(cm)<under(rm))++lessLateral;
        describe("cyclic",seed,f,cyc);describe("unprotected-equal-Si",seed,f,raw);describe("smooth-reference-equal-Si",seed,f,smooth);
        if(!dir.empty()&&seed==20261230ull){
            image(dir/"90-cyclic.ppm",cyc.section());image(dir/"91-unprotected.ppm",raw.section());image(dir/"92-smooth-reference.ppm",smooth.section());
            std::ofstream csv(dir/"row-widths.csv");csv<<"row,cyclic-narrow,cyclic-wide,unprotected-narrow,unprotected-wide,smooth-narrow,smooth-wide\n";
            for(int y=0;y<f.section.height-f.surface;++y){
                csv<<y;for(const auto* m:{&cm,&rm,&sm})for(const auto& q:m->feature)csv<<','<<(static_cast<unsigned>(y)<q.widthByDepth.size()?q.widthByDepth[y]:0);
                csv<<'\n';
            }
        }
    }
    require(lessLateral==3,"retained coating reduces under-mask removal on all pinned synthetic controls");
    std::cout<<"lower cumulative under-mask removal at matched Si in "<<lessLateral<<"/3 seeds (not a universal anisotropy claim)\n";
    // Sealed ideally protected mask, zero supply and exhausted material reservoirs.
    Lab sealed(siliconTrenches(true).section,42,12000,12000);auto c=initialDeepEtchCursor(DeepEtchStyle::Cyclic);
    for(unsigned i=0;i<2*(k.coatTicks+k.clearTicks+k.removeTicks);++i)stepDeepEtch(sealed,DeepEtchStyle::Cyclic,k,c);
    invariant(siliconTrenches(true),sealed);require(sealed.ledger().removed[Si]==0,"sealed Si unchanged");
    Lab off(f.section,42,12000,12000);c=initialDeepEtchCursor(DeepEtchStyle::Cyclic);auto before=c;auto zero=k;zero.activity=0;
    for(int i=0;i<5;++i){auto d=stepDeepEtch(off,DeepEtchStyle::Cyclic,zero,c);require(d.emitted==0,"zero packets");}
    require(off.section()==f.section&&off.ledger()==Ledger{}&&c==before,"off freezes physically observable state and cursor");
    Lab dry(f.section,42,12000,0);c=initialDeepEtchCursor(DeepEtchStyle::Cyclic);before=c;
    require(stepDeepEtch(dry,DeepEtchStyle::Cyclic,k,c).emitted==0&&c==before,"coating stock exhausted freezes phase");
    // Resume partway through each phase with canonical material state plus versioned phase record.
    for(unsigned cut:{1u,k.coatTicks+1,k.coatTicks+k.clearTicks+2}){
        Lab l(f.section,314,12000,12000);auto cur=initialDeepEtchCursor(DeepEtchStyle::Cyclic);
        for(unsigned i=0;i<cut;++i)stepDeepEtch(l,DeepEtchStyle::Cyclic,k,cur);
        std::ostringstream ds;saveDeepEtchCursor(ds,DeepEtchStyle::Cyclic,k,cur);
        std::istringstream ls(snapshot(l));auto loaded=Lab::load(ls);
        DeepEtchStyle sty=DeepEtchStyle::SmoothReference;DeepEtchKnobs nk{};DeepEtchCursor nc{};
        std::istringstream is(ds.str());loadDeepEtchCursor(is,sty,nk,nc);
        require(sty==DeepEtchStyle::Cyclic&&nk==k&&nc==cur,"phase checkpoint preserved");
        unsigned remain=2*(k.coatTicks+k.clearTicks+k.removeTicks)-cut;
        for(unsigned i=0;i<remain;++i){stepDeepEtch(l,DeepEtchStyle::Cyclic,k,cur);stepDeepEtch(loaded,sty,nk,nc);}
        require(snapshot(l)==snapshot(loaded)&&cur==nc,"exact deterministic interrupted-phase continuation");
        l.reset();cur=initialDeepEtchCursor(DeepEtchStyle::Cyclic);
        require(l.section()==f.section&&l.ledger()==Ledger{}&&cur.completedCycles==0,"reference and cursor reset");
    }
    auto sty=DeepEtchStyle::Cyclic;auto nk=k;auto nc=initialDeepEtchCursor(sty);auto keep=nc;
    bool rejected=false;try{std::istringstream bad("SIFT_DRIE_PHASE 1 0 100 2 4 6 0 3 0");loadDeepEtchCursor(bad,sty,nk,nc);}catch(const std::runtime_error&){rejected=true;}
    require(rejected&&sty==DeepEtchStyle::Cyclic&&nk==k&&nc==keep,"malformed checkpoint transactional rejection");
    rejected=false;try{std::istringstream bad("SIFT_DRIE_PHASE 1 0 100 2 4 6 -1 0 0");loadDeepEtchCursor(bad,sty,nk,nc);}catch(const std::runtime_error&){rejected=true;}
    require(rejected&&nc==keep,"negative or oversized cycle count rejected");
    auto invalid=k;invalid.coatTicks=0;rejected=false;
    try{deepEtchPlan(DeepEtchStyle::Cyclic,DeepEtchPhase::Coat,invalid);}catch(const std::invalid_argument&){rejected=true;}
    require(rejected,"zero phase duration rejected");
    rejected=false;
    try{deepEtchPlan(DeepEtchStyle::Unprotected,DeepEtchPhase::Coat,k);}catch(const std::invalid_argument&){rejected=true;}
    require(rejected,"unprotected comparator disallows coating phase");
    std::cout<<"PASS: "<<checks<<" checks; Stage D canonical cyclic material and matched controls executed. No calibrated process or equipment claim.\n";
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}return 0;
}

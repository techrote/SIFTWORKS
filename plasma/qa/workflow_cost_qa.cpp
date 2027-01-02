// SPDX-License-Identifier: GPL-3.0-only
// Native, dimensionless software scaling witness; not a physical process benchmark.
#include "../app/session.hpp"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
using Clock=std::chrono::steady_clock;
using Millis=std::chrono::duration<double,std::milli>;
std::uint64_t checks=0;
void require(bool good,const char* why){++checks;if(!good)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream out;s.save(out);return out.str();}
Session restore(const std::string& s,bool expectedLegacy=false){
    bool legacy=!expectedLegacy;std::istringstream in(s);auto r=Session::load(in,legacy);
    require(legacy==expectedLegacy,"save format");return r;
}
template<class Action> void time(std::vector<double>& v,Action a){
    const auto t=Clock::now();a();v.push_back(Millis(Clock::now()-t).count());
}
std::string stats(std::vector<double> v){
    std::sort(v.begin(),v.end());
    const auto middle=v[v.size()/2];
    const auto p95=v[(95*v.size()+99)/100-1];
    std::ostringstream s;s<<std::fixed<<std::setprecision(4)<<middle<<"/"<<p95;
    return s.str();
}
Section specimen(int w,int h){
    // Invented geometry: repeated raised substrate strips and a sparse mask,
    // plus a fixed aligned severity plane for exercising diagnostic traversal.
    Section s{w,h,"Virtual QA scaling grid",std::vector<Material>(w*h,Material::Empty),
              std::vector<std::uint8_t>(w*h)};
    for(int x=0;x<w;++x){
        const int top=h/3+((x/8)%2?2:0);
        for(int y=top;y<h;++y){
            s.cells[y*w+x]=y<top+3?Material::AlGaN:Material::GaN;
            if(y<top+2)s.damage[y*w+x]=static_cast<std::uint8_t>(1+(x%7)*36);
        }
        if((x/8)%4==0) s.cells[(top-1)*w+x]=Material::Mask;
    }
    return s;
}
Session fresh(int w,int h,unsigned radius,bool dark=false){
    Lab lab(specimen(w,h),17);
    std::ostringstream raw;lab.save(raw);
    auto s=restore(raw.str(),true);
    FieldSpec field;field.radius=radius;
    field.sourceX=int(radius)/2;field.sinkX=-int(radius)/2;
    // Default virtual weights; the control only disables all toy source emission.
    if(dark)field.sourceWeight=0;
    require(s.setField(field),"set field");
    require(s.setRegions({{0,w/3},{w/3,2*w/3},{2*w/3,w}}),"set complete partition");
    return s;
}
void audit(const Session& s,const std::vector<WorkflowReadout>& rows,const Diagnostics& diag){
    const auto& lab=s.lab();
    const auto& f=*s.field();
    std::array<std::uint64_t,3> projected{};
    for(auto col:s.fieldColumns())for(unsigned i=0;i<3;++i)projected[i]+=col[i];
    require(projected==f.directions&&f.source==f.sink+f.retained,"independent field sum");
    const auto& ref=lab.reference();const auto& cp=s.afterEtch()->section();const auto& live=lab.section();
    Counts occupied{},removed{},added{};std::uint64_t severity=0,damage=0;
    for(std::size_t j=0;j<ref.cells.size();++j){
        auto a=ref.cells[j],b=cp.cells[j],c=live.cells[j];
        ++occupied[unsigned(c)];
        if(a!=b){require(a!=Material::Mask&&b==Material::Empty,"actual etch-only coordinate");++removed[unsigned(a)];}
        if(b!=c){require(b==Material::Empty&&c==Material::Film,"actual coat-only coordinate");++added[unsigned(c)];}
        if(live.damage[j]){++damage;severity+=live.damage[j];}
    }
    require(occupied==diag.occupancy&&removed==lab.ledger().removed&&added==lab.ledger().added,"independent state count");
    require(damage==diag.damagedCells&&severity==diag.severitySum,"independent stored-severity total");
    require(lab.balanced(),"native ledger balanced");
    require(lab.ledger().acceptedEtch>0&&lab.ledger().acceptedFilm>0,"both genuine material changes");
    Counts rp{},rr{};std::uint64_t film=0;
    require(rows.size()==3,"three reported regions");
    for(auto& row:rows){
        film+=row.newFilm;
        for(unsigned m=0;m<material_count;++m){rp[m]+=row.present[m];rr[m]+=row.removed[m];}
    }
    require(rp==occupied&&rr==removed&&film==lab.ledger().acceptedFilm,"complete partition equals actual change");
}
void run(int w,int h,unsigned radius){
    auto s=fresh(w,h,radius);
    // Matched dark witness: no physical model is implied by these arbitrary drawing units.
    auto dark=fresh(w,h,radius,true);const auto darkStart=bytes(dark);
    for(int i=0;i<3;++i)require(dark.step().emitted==0,"dark emits zero");
    require(bytes(dark)==darkStart,"dark state byte unchanged");
    std::vector<double> stepTimes,diagTimes,balanceTimes,workflowTimes,saveTimes,loadTimes,fieldTimes;
    for(int i=0;i<12;++i)time(stepTimes,[&]{s.step();});
    require(s.captureAfterEtch(),"capture real etch");
    const auto checkpoint=bytes(s);
    require(!s.step().emitted&&bytes(s)==checkpoint,"frozen removal refusal preserves state");
    require(s.select(Mode::ReferenceDeposit),"switch to fictional film");
    for(int i=0;i<6;++i)time(stepTimes,[&]{s.step();});
    // Independent interrupted path; compare exact bytes after resumed completion.
    auto resumed=restore(bytes(s));
    for(int i=0;i<6;++i){time(stepTimes,[&]{s.step();});resumed.step();}
    require(bytes(s)==bytes(resumed),"resumed continuation exact");
    const auto frozen=bytes(s);
    auto reopened=restore(frozen);
    require(bytes(reopened)==frozen,"exact final save");
    Diagnostics diag{};bool balanced=false;std::vector<WorkflowReadout> rows;
    std::string data;
    Field generated;
    LaunchColumns projected;
    // Warm all CPU readback paths before timing: no GDI or raster performance claim.
    diag=s.lab().diagnostics();balanced=s.lab().balanced();rows=s.workflow();
    audit(s,rows,diag);
    for(int n=0;n<21;++n){
        // Same numerical state every pass, separate from mutation work.
        time(diagTimes,[&]{diag=s.lab().diagnostics();});
        time(balanceTimes,[&]{balanced=s.lab().balanced();});
        time(workflowTimes,[&]{rows=s.workflow();});
        time(fieldTimes,[&]{generated=sampleField(s.field()->spec);projected=projectField(generated,w);});
        time(saveTimes,[&]{data=bytes(s);});
        // Loading involves reconstructing the field and validating frozen state, unlike a step.
        time(loadTimes,[&]{reopened=restore(data);});
        require(balanced&&data==frozen&&projected==s.fieldColumns(),"read-only state and field projection");
    }
    audit(s,rows,diag);require(bytes(reopened)==frozen&&bytes(s)==frozen,"readbacks and reopen exact");
    require(!s.setRegions({{0,w/2},{w/2-1,w}})&&bytes(s)==frozen,"overlap refusal");
    const auto& l=s.lab().ledger();
    std::cout<<w<<'x'<<h<<','<<w*h<<','<<s.field()->sites.size()<<','<<l.acceptedEtch<<','<<l.acceptedFilm<<','<<frozen.size()<<','
             <<stats(stepTimes)<<','<<stats(diagTimes)<<','<<stats(balanceTimes)<<','<<stats(workflowTimes)<<','
             <<stats(fieldTimes)<<','<<stats(saveTimes)<<','<<stats(loadTimes)<<'\n';
}
}
int main(){
try{
    std::cout<<"Drawing grid,cells,field sites,actual removed,actual film,save bytes,step ms median/p95,diagnostics ms,ledger check ms,workflow readback ms,field setup+projection ms,save ms,load ms\n";
    run(64,48,4);run(128,96,8);run(256,192,16);run(512,384,32);
    std::cout<<"Native workflow cost/isolation QA PASS "<<checks<<" checks. No GPU/GDI measurement.\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}

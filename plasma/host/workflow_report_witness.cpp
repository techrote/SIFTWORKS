// SPDX-License-Identifier: GPL-3.0-only
#include "app/workflow_report.hpp"
#include <iostream>
#include <map>
#include <sstream>
#include <tuple>
using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
std::string report(const Session& s){std::ostringstream o;writeWorkflowReport(s,o);return o.str();}
unsigned checks=0;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
using Key=std::tuple<int,int,std::string,unsigned,std::string,std::string>;
using Values=std::map<Key,std::uint64_t>;
Values unpack(const Session& s,const std::string& data){
    std::istringstream input(data);std::string line;
    check(bool(std::getline(input,line))&&line=="checkpoint_tick,live_tick,region_begin,region_end,scope,id,label,metric,direction,value","CSV header");
    Values out;
    while(std::getline(input,line)){
        std::istringstream in(line);std::array<std::string,10> a{};
        for(auto& item:a)check(bool(std::getline(in,item,',')),"CSV field count");
        check(in.eof(),"no trailing fields");
        check(std::stoull(a[0])==s.afterEtch()->tick()&&std::stoull(a[1])==s.lab().tick(),"checkpoint/live identity");
        unsigned id=std::stoul(a[5]);
        if(a[4]=="material")check(a[6]==workflowMaterials.at(id),"material identity");
        else if(a[4]=="severity_bin")check(a[6]==severityLabels.at(id),"severity bin identity");
        else check(a[4]=="region"&&a[6]=="region","region label");
        Key key{std::stoi(a[2]),std::stoi(a[3]),a[4],id,a[7],a[8]};
        check(out.emplace(std::move(key),std::stoull(a[9])).second,"duplicate key");
    }
    return out;
}
void verify(const Session& s,bool severity){
    const auto saved=bytes(s),csv=report(s);auto data=unpack(s,csv);check(bytes(s)==saved,"read-only report");
    std::uint64_t allRemoved=0,film=0,damaged=0;
    for(const auto& r:s.workflow()){
        auto value=[&](std::string scope,unsigned id,std::string metric,std::string dir="none"){
            Key k{r.window.begin,r.window.end,std::move(scope),id,std::move(metric),std::move(dir)};
            auto it=data.find(k);check(it!=data.end(),"missing row");auto result=it->second;data.erase(it);return result;
        };
        auto region=[&](std::string metric){return value("region",0,std::move(metric));};
        check(region("new_film_cells")==r.newFilm&&region("inaccessible_film_cells")==r.unreachableFilm,"actual film census");
        check(region("columns_with_substrate")==r.columnsWithSubstrate&&region("deepest_removed_cell")==r.deepestRemovedCell,"region metrics");
        check(region("severity_measured")==unsigned(severity),"absent severity distinct");
        const auto& o=r.origins;
        check(region("removed_sites_still_empty")==o.removedStillEmpty&&
              region("removed_sites_refilled_by_film")==o.removedRefilled,"removed coordinates report");
        check(region("film_original_open_void")==o.originalOpenFilm&&
              region("film_original_enclosed_void")==o.originalEnclosedFilm,"original void film report");
        check(region("original_enclosed_void_opened_by_removal")==o.originalEnclosedOpened&&
              region("film_newly_opened_original_void")==o.newlyOpenedFilm,"newly opened coordinates report");
        check(workflowLine(r,workflowRecess).find("refilled by film "+std::to_string(o.removedRefilled))!=std::string::npos,
              "shared removed coordinates display");
        check(workflowLine(r,workflowVoid).find("film there "+std::to_string(o.newlyOpenedFilm))!=std::string::npos,
              "shared newly opened display");
        const auto& v=r.voidAccess;
        check(region("void_before_open_cells")==v.beforeOpen&&region("void_before_enclosed_cells")==v.beforeEnclosed,"before access");
        check(region("void_prep_open_cells")==v.afterPrepOpen&&region("void_prep_enclosed_cells")==v.afterPrepEnclosed,"preparation access");
        check(region("void_live_open_cells")==v.finalOpen&&region("void_live_enclosed_cells")==v.finalEnclosed,"live access");
        check(region("void_open_filled_cells")==v.openFilled&&region("void_enclosed_filled_cells")==v.enclosedFilled,"filled access");
        check(region("void_still_empty_newly_closed_cells")==v.closedByCoating,"still Empty closure");
        check(region("void_old_open_newly_closed_cells")==v.closedByCoating-v.openedThenClosed-v.removedThenClosed&&
              region("void_reopened_then_closed_cells")==v.openedThenClosed&&
              region("void_newly_emptied_then_closed_cells")==v.removedThenClosed,"closure origins");
        auto visit=workflowLine(r,workflowAccess),closure=workflowLine(r,workflowClosure);
        check(visit.find("open/enclosed cells (before > prep > live) "+std::to_string(v.beforeOpen)+"/"+std::to_string(v.beforeEnclosed)
            +" > "+std::to_string(v.afterPrepOpen)+"/"+std::to_string(v.afterPrepEnclosed)
            +" > "+std::to_string(v.finalOpen)+"/"+std::to_string(v.finalEnclosed))!=std::string::npos,"exact access view");
        check(closure.find("still-empty newly closed "+std::to_string(v.closedByCoating))!=std::string::npos&&
              closure.find("old open/reopened/new empty "+std::to_string(v.closedByCoating-v.openedThenClosed-v.removedThenClosed)+
                "/"+std::to_string(v.openedThenClosed)+"/"+std::to_string(v.removedThenClosed))!=std::string::npos,"exact closure view");
        check(v.afterPrepOpen==v.finalOpen+v.openFilled+v.closedByCoating,"access partition invariant");
        for(unsigned m=0;m<material_count;++m){
            auto removed=value("material",m,"removed_cells"),present=value("material",m,"live_cells");
            check(removed==r.removed[m]&&present==r.present[m],"material row parity");
            allRemoved+=removed;
            for(unsigned d=0;d<3;++d){
                auto dir=std::string(directionLabels[d]);
                check(value("material",m,"exposed_faces",dir)==r.interfaces[m][d].exposed,"face denominator");
                check(value("material",m,"coated_faces",dir)==r.interfaces[m][d].coated,"actual film contact");
            }
            if(m){auto view=workflowLine(r,m);check(view.find(workflowMaterials[m])!=std::string::npos&&view.find("removed "+std::to_string(removed)+" | live cells "+std::to_string(present))!=std::string::npos,"shared material display");}
        }
        film+=r.newFilm;
        auto display=workflowLine(r,workflowDamage);
        if(severity){
            auto& a=r.severity;
            check(region("initial_damaged_cells")==a.initialCells&&region("removed_damaged_cells")==a.removedCells&&region("remaining_damaged_cells")==a.remainingCells,"severity counts");
            check(region("initial_severity_sum")==a.initialSum&&region("removed_severity_sum")==a.removedSum&&region("remaining_severity_sum")==a.remainingSum,"severity sums");
            damaged+=a.remainingSum;
            for(unsigned b=0;b<4;++b){
                check(value("severity_bin",b,"retained_substrate_cells")==a.retainedBins[b],"retained substrate bin");
                for(unsigned d=0;d<3;++d){
                    auto dir=std::string(directionLabels[d]);
                    check(value("severity_bin",b,"exposed_faces",dir)==a.faceBins[b][d].exposed,"bin exposed");
                    check(value("severity_bin",b,"coated_faces",dir)==a.faceBins[b][d].coated,"bin coated");
                }
            }
            check(display.find("coverage, not healing")!=std::string::npos,"severity caveat");
        }else check(display.find("unavailable")!=std::string::npos,"missing severity display");
    }
    check(data.empty(),"unexpected rows");check(allRemoved==s.lab().ledger().acceptedEtch&&film==s.lab().ledger().acceptedFilm,"full coverage inventory");
    if(severity)check(damaged==s.lab().diagnostics().severitySum,"live stored substrate severity");
    bool legacy=true;std::istringstream in(saved);auto resumed=Session::load(in,legacy);
    check(!legacy&&bytes(resumed)==saved&&report(resumed)==csv,"exact report after reopen");
}
void gallery(){
    Session s;check(s.authorGallery(examples::GalleryDrawing{{5,3,3,true},{7,4,4,false}}),"author virtual gallery");
    for(int i=0;i<4;++i)s.step();
    check(s.captureAfterEtch(),"gallery checkpoint");
    verify(s,false);
    for(const auto& r:s.workflow())check(!r.voidAccess.closedByCoating&&!r.voidAccess.openFilled&&!r.voidAccess.enclosedFilled,"no-coat closure zero");
    check(s.select(Mode::ReferenceDeposit),"reference film");
    for(int i=0;i<12;++i)s.step();
    std::uint64_t closed=0,film=0;
    for(const auto& r:s.workflow()){closed+=r.voidAccess.closedByCoating;film+=r.newFilm;}
    check(closed>0&&film==s.lab().ledger().acceptedFilm&&s.lab().balanced(),"actual gallery closure and inventory");
    verify(s,false);
    std::cout<<"Virtual gallery removed/film/still-Empty newly closed "<<s.lab().ledger().acceptedEtch<<"/"<<film<<"/"<<closed<<"\n";
}
void trial(Sample sample,bool severity){
    Session s;s.sample(sample);
    if(severity){check(s.select(Mode::PolishSelective),"select polish");check(s.runPolishEndpoint(300).reached,"matched specimen prep");}
    else for(int i=0;i<12;++i)s.step();
    check(s.captureAfterEtch(),"capture");verify(s,severity);
    check(s.select(Mode::PECVD),"select coating");for(int i=0;i<8;++i)s.step();
    check(s.lab().balanced()&&s.lab().ledger().acceptedFilm>0,"actual film");
    verify(s,severity);
    check(s.shiftRegionBoundary(s.regions()[0].end+1),"edit real columns");verify(s,severity);
    const auto snapshot=bytes(s);std::ostringstream fail;fail.setstate(std::ios::badbit);
    bool refused=false;try{writeWorkflowReport(s,fail);}catch(const std::runtime_error&){refused=true;}
    check(refused&&bytes(s)==snapshot,"failed report leaves session intact");
    if(sample==Sample::SealedMesa)check(s.lab().ledger().acceptedEtch==0,"sealed control");
}
}
int main(){try{
    Session fresh;std::ostringstream none;bool refused=false;
    try{writeWorkflowReport(fresh,none);}catch(const std::logic_error&){refused=true;}
    check(refused&&none.str().empty(),"must freeze before report");
    trial(Sample::InP,false);trial(Sample::SealedMesa,false);trial(Sample::SiCDamaged,true);gallery();
    std::cout<<"Workflow report PASS "<<checks<<" checks (dimensionless grid observations).\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}

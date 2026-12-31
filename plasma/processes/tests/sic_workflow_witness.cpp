// SPDX-License-Identifier: GPL-3.0-only
#include "../../app/session.hpp"
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Session reopen(const Session& s){
    std::istringstream in(bytes(s));bool legacy=true;auto out=Session::load(in,legacy);
    check(!legacy&&bytes(s)==bytes(out),"canonical round trip");return out;
}
unsigned mat(Material m){return static_cast<unsigned>(m);}
std::uint64_t total(const Counts& c){return std::accumulate(c.begin(),c.end(),std::uint64_t{});}
struct Result {
    std::uint64_t severity=0, damaged=0, removed=0, film=0, emitted=0, exposedDamage=0, coatedDamage=0;
    bool operator==(const Result&)const=default;
};
Result reconcile(const Session& s){
    Result q;
    auto regions=s.workflow();const auto& origin=s.lab().reference();const auto& etched=s.afterEtch()->section();
    auto diag=s.lab().diagnostics();
    for(auto& r:regions){
        auto& d=r.severity;check(d.measured,"actual aligned damage data");
        std::uint64_t initial=0,removed=0,retained=0,s0=0,sRemoved=0,sRetained=0;
        std::array<std::uint64_t,4> bins{};
        for(int y=0;y<origin.height;++y)for(int x=r.window.begin;x<r.window.end;++x){
            if(origin.at(x,y)!=Material::SiC)continue;
            unsigned sev=origin.damageAt(x,y);if(sev){++initial;s0+=sev;}
            if(etched.at(x,y)==Material::SiC){
                ++bins[sev==0?0:1+(sev-1)/85];if(sev){++retained;sRetained+=sev;}
                check(s.lab().section().damageAt(x,y)==sev,"coating cannot heal stored severity");
            }else if(sev){++removed;sRemoved+=sev;}
        }
        check(d.initialCells==initial&&d.removedCells==removed&&d.remainingCells==retained,"independent grid damage provenance");
        check(d.initialSum==s0&&d.removedSum==sRemoved&&d.remainingSum==sRetained,"independent severity sums");
        check(d.retainedBins==bins&&d.initialSum==d.removedSum+d.remainingSum,"partition severity conservation");
        for(unsigned j=0;j<3;++j){
            FaceCoverage f{};
            for(unsigned bin=0;bin<4;++bin){
                auto c=d.faceBins[bin][j];check(c.coated<=c.exposed,"coating subset");
                f.exposed+=c.exposed;f.coated+=c.coated;
                if(bin){q.exposedDamage+=c.exposed;q.coatedDamage+=c.coated;}
            }
            check(f==r.interfaces[mat(Material::SiC)][j],"damage bins reconcile all true SiC faces");
        }
        q.severity+=d.remainingSum;q.damaged+=d.remainingCells;
        q.removed+=total(r.removed);q.film+=r.newFilm;
        check(r.unreachableFilm==0,"accessible coating");
    }
    check(q.severity==diag.severitySum&&q.damaged==diag.damagedCells,"native live severity preserved");
    check(q.removed==s.lab().ledger().acceptedEtch&&q.film==s.lab().ledger().acceptedFilm&&s.lab().balanced(),"canonical conservation");
    q.emitted=s.lab().ledger().emittedFilm;
    return q;
}
Result trial(Sample sample,bool selective){
    Session s;s.sample(sample);
    check(s.select(selective?Mode::PolishSelective:Mode::PolishOrdinary),"ordinary/selective selection");
    check(s.setRegions({{0,24},{24,61},{61,96}}),"unequal feature regions");
    check(s.knob(0,100),"virtual source");
    auto endpoint=s.runPolishEndpoint(300);
    if(sample==Sample::SiCSealed)check(!endpoint.reached&&endpoint.accepted==0,"sealed control cannot reach endpoint");
    else check(endpoint.reached&&endpoint.accepted==300,"actual matched accepted removal");
    check(s.captureAfterEtch()&&!s.captureAfterEtch(),"immutable etch checkpoint");
    auto frozen=s.afterEtch()->section();
    auto pre=reconcile(s);check(pre.film==0&&pre.coatedDamage==0,"before coating has zero contacts");
    check(s.select(Mode::PECVD),"continue same specimen in continuous deposition");
    check(s.knob(0,0),"source-off");auto old=s.lab().section();s.step();
    check(s.lab().section()==old&&reconcile(s)==pre,"source-off no film or severity change");
    check(s.knob(0,70),"virtual source resumed");
    for(int i=0;i<8;++i)s.step();
    auto q=reconcile(s);
    check(s.afterEtch()->section()==frozen&&q.severity==pre.severity&&q.damaged==pre.damaged&&q.removed==pre.removed,"coating preserves prior substrate history");
    check(q.emitted>0,"actual packet issuance");
    if(sample!=Sample::SiCSealed){check(q.film>0&&q.exposedDamage==pre.exposedDamage,"actual coating and frozen face denominator");}
    else {
        check(!q.removed&&!q.exposedDamage&&!q.coatedDamage,"sealed substrate not credited");
        for(int y=5;y<old.height;++y)for(int x=0;x<old.width;++x)
            check(s.lab().section().at(x,y)==old.at(x,y),"no film below sealed mask");
    }
    auto r=reopen(s);
    check(reconcile(r)==q,"regional readout round trip");
    check(s.shiftRegionBoundary(29)&&r.shiftRegionBoundary(29)&&reconcile(s)==q,"repartition preserves whole-region census");
    for(int i=0;i<2;++i){s.step();r.step();}
    check(bytes(s)==bytes(r),"exact save continuation");
    auto final=reconcile(s);check(final.severity==q.severity&&final.film>=q.film,"continued coating no healing");
    std::cout<<(selective?"selective":"ordinary")<<" sample "<<unsigned(sample)
             <<" removed "<<q.removed<<" residual severity "<<q.severity<<" damaged cells "<<q.damaged
             <<" film "<<q.film<<"/"<<q.emitted<<" damaged faces coated "<<q.coatedDamage<<"/"<<q.exposedDamage<<"\n";
    return q;
}
void grid(){
    Section a{5,4,"tiny synthetic severity contrast",std::vector<Material>(20,Material::Empty),std::vector<std::uint8_t>(20)};
    auto put=[](Section& s,int x,int y,Material m,unsigned v){auto j=y*s.width+x;s.cells[j]=m;s.damage[j]=std::uint8_t(v);};
    put(a,1,2,Material::SiC,85);put(a,2,2,Material::SiC,86);put(a,3,2,Material::SiC,255);
    auto e=a;put(e,2,2,Material::Empty,0);
    auto f=e;put(f,2,2,Material::Film,0);
    const std::array<FeatureWindow,2> windows={FeatureWindow{0,2},FeatureWindow{2,5}};
    auto d=measureWorkflow(a,e,f,windows);
    check(d[0].severity.remainingSum==85&&d[0].severity.retainedBins[1]==1,"bin 1 endpoint");
    check(d[1].severity.removedSum==86&&d[1].severity.remainingSum==255&&d[1].severity.retainedBins[3]==1,"bin 2 removed and bin 3 retained");
    auto side=static_cast<unsigned>(FaceDirection::Side);
    check(d[0].severity.faceBins[1][side].coated==1&&d[1].severity.faceBins[3][side].coated==1,"cross-region exact incidence");
    auto bad=f;bad.damage[2*5+3]=0;bool rejected=false;
    try{measureWorkflow(a,e,bad,windows);}catch(std::invalid_argument&){rejected=true;}
    check(rejected,"coating cannot erase damage");
    a.damage.clear();e.damage.clear();f.damage.clear();d=measureWorkflow(a,e,f,windows);
    check(!d[0].severity.measured&&!d[1].severity.measured&&d[0].severity.remainingSum==0,"absent plane unavailable not clean");
}
}
int main(){try{
    grid();
    auto ordinary=trial(Sample::SiCDamaged,false), selective=trial(Sample::SiCDamaged,true);
    check(ordinary.removed==selective.removed&&ordinary.emitted==selective.emitted,"equal preparation removal and equal virtual film issuance");
    check(selective.severity<ordinary.severity,"native toy severity preference remains visible after coating");
    auto c0=trial(Sample::SiCClean,false),c1=trial(Sample::SiCClean,true);
    check(c0==c1&&!c0.severity&&!c1.exposedDamage,"clean matched control no invented preference");
    trial(Sample::SiCSealed,true);
    std::cout<<"SiC preparation coating workflow PASS "<<checks<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}

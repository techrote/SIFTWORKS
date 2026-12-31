// SPDX-License-Identifier: GPL-3.0-only
#include "app/readout_cache.hpp"
#include "app/workflow_report.hpp"
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void require(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
bool diagnosticsEqual(const Diagnostics& a,const Diagnostics& b) {
    return a.occupancy==b.occupancy&&a.removed==b.removed&&a.added==b.added&&
        a.exposedColumns==b.exposedColumns&&a.maxNetRecess==b.maxNetRecess&&
        a.maxNetGrowth==b.maxNetGrowth&&a.damagedCells==b.damagedCells&&
        a.severitySum==b.severitySum&&a.referenceDamagedCells==b.referenceDamagedCells&&
        a.referenceSeveritySum==b.referenceSeveritySum&&a.substrateRange==b.substrateRange&&
        a.surfaceRange==b.surfaceRange&&a.damageDepthBins==b.damageDepthBins;
}
bool rowsEqual(const processes::WorkflowReadout& a,const processes::WorkflowReadout& b) {
    return a.window.begin==b.window.begin&&a.window.end==b.window.end&&a.removed==b.removed&&
        a.present==b.present&&a.newFilm==b.newFilm&&a.unreachableFilm==b.unreachableFilm&&
        a.columnsWithSubstrate==b.columnsWithSubstrate&&a.deepestRemovedCell==b.deepestRemovedCell&&
        a.interfaces==b.interfaces&&a.severity==b.severity&&a.origins==b.origins;
}
void compare(ReadoutCache& cache,const Session& s) {
    const auto& l=cache.live(s);
    require(diagnosticsEqual(l.diagnostics,s.lab().diagnostics()),"stale live diagnostics");
    require(l.balanced==s.lab().balanced(),"stale ledger status");
    const auto layouts=processes::referenceLayouts(s.lab().reference());
    require(l.layouts.size()==layouts.size(),"stale layout count");
    for(std::size_t i=0;i<layouts.size();++i)
        require(l.layouts[i].kind==layouts[i].kind&&sameWindows(l.layouts[i].windows,layouts[i].windows),"stale layout");
    const auto& cached=cache.workflow(s);
    const auto raw=s.workflow();
    require(cached.size()==raw.size(),"stale workflow size");
    for(std::size_t i=0;i<raw.size();++i) require(rowsEqual(cached[i],raw[i]),"stale workflow row");
}
std::string snapshot(const Session& s){std::ostringstream out;s.save(out);return out.str();}
Session from(const std::string& s){std::istringstream in(s);bool legacy=false;auto r=Session::load(in,legacy);require(!legacy,"legacy");return r;}
}
int main(){
    try{
        Session s;
        ReadoutCache cache;
        compare(cache,s);
        require(cache.liveBuilds()==1&&cache.workflowBuilds()==1,"initial fill");
        for(int i=0;i<10;++i)compare(cache,s);
        require(cache.liveBuilds()==1&&cache.workflowBuilds()==1,"unchanged repaints recompute");
        s.step();compare(cache,s);
        require(cache.liveBuilds()==2&&cache.workflowBuilds()==2,"step does not invalidate");
        require(s.captureAfterEtch(),"existing workflow fixture must capture");
        compare(cache,s);
        require(cache.liveBuilds()==2&&cache.workflowBuilds()==3,"checkpoint identity not tracked");
        require(s.shiftRegionBoundary(s.regions().front().end+1),"edit regions");
        compare(cache,s);
        require(cache.liveBuilds()==2&&cache.workflowBuilds()==4,"region-only edit retraces whole live state");
        require(s.select(Mode::ReferenceDeposit),"select existing continuous workflow mode");
        compare(cache,s);
        require(cache.liveBuilds()==2&&cache.workflowBuilds()==4,"mode-only edit invalidation");
        s.step();compare(cache,s);
        require(cache.liveBuilds()==3&&cache.workflowBuilds()==5,"coating turn not invalidated");
        const auto checkpoint=snapshot(s);
        std::ostringstream baselineReport;writeWorkflowReport(s,baselineReport);
        const auto before=cache.liveBuilds(),beforeRows=cache.workflowBuilds();
        s=from(checkpoint);compare(cache,s);
        require(cache.liveBuilds()==before+1&&cache.workflowBuilds()==beforeRows+1,"same-tick load not invalidated");
        require(snapshot(s)==checkpoint,"readout mutated persisted state");
        // Existing toy workflow unchanged during static view redraws. Same
        // public computations in both arms; no simulated step time claimed.
        using Clock=std::chrono::steady_clock;
        constexpr unsigned n=400;
        std::uint64_t a=0,b=0;
        auto start=Clock::now();
        for(unsigned i=0;i<n;++i){
            auto d=s.lab().diagnostics();
            auto r=s.workflow();
            a+=d.occupancy[0]+r.front().present[0]+s.lab().balanced()+processes::referenceLayouts(s.lab().reference()).size();
        }
        auto mid=Clock::now();
        ReadoutCache hot;
        for(unsigned i=0;i<n;++i){
            const auto& l=hot.live(s);const auto& r=hot.workflow(s);
            b+=l.diagnostics.occupancy[0]+r.front().present[0]+l.balanced+l.layouts.size();
        }
        auto end=Clock::now();
        require(a==b&&a!=0,"matched benchmark checksum");
        require(hot.liveBuilds()==1&&hot.workflowBuilds()==1,"400 identical paints must build once");
        require(snapshot(s)==checkpoint,"benchmark changed save");
        std::ostringstream hotReport;writeWorkflowReport(s,hotReport);
        require(hotReport.str()==baselineReport.str(),"uncached authoritative report changed");
        s.reset();compare(cache,s);
        require(cache.workflow(s).empty(),"old rows persisted after reset");
        const auto afterReset=cache.liveBuilds();
        s.sample(Sample::InP);compare(cache,s);
        require(cache.liveBuilds()==afterReset+1,"equal-tick specimen replacement not invalidated");
        require(cache.workflow(s).empty(),"old rows persisted after replacement");
        auto old=snapshot(s);
        s=from(old);compare(cache,s);
        require(snapshot(s)==old,"replacement cache changed snapshot");
        const auto afterOpen=cache.liveBuilds();
        s.sample(Sample::SiCDamaged);compare(cache,s);
        require(cache.liveBuilds()==afterOpen+1&&!s.lab().reference().damage.empty()&&cache.live(s).diagnostics.referenceDamagedCells>0,
                "same-tick reference/severity replacement reused census");
        require(cache.workflow(s).empty(),"old workflow from different reference");
        auto ms=[](auto d){return std::chrono::duration<double,std::milli>(d).count();};
        std::cout<<"Presentation cache PASS "<<checks<<" checks; "<<n<<" repeated static reads: raw "<<ms(mid-start)
                 <<" ms, cached "<<ms(end-mid)<<" ms, checksum "<<a<<", builds "
                 <<hot.liveBuilds()<<"/"<<hot.workflowBuilds()<<". No solver/render frame timing.\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<checks<<": "<<e.what()<<'\n';return 1;}
}

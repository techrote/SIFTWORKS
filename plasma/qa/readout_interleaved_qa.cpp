// SPDX-License-Identifier: GPL-3.0-only
// Independent cache/partition QA for arbitrary fictional drawing-cell counts.
// This is not real etch/deposition process calibration or equipment guidance.
#include "app/readout_cache.hpp"
#include "app/workflow_report.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0, views=0;
void check(bool b,const char* msg){++checks;if(!b)throw std::runtime_error(msg);}
template<class T>std::string saved(const T& t){std::ostringstream out;t.save(out);return out.str();}
Session reopened(const Session& s){auto bytes=saved(s);std::istringstream in(bytes);bool legacy=true;auto result=Session::load(in,legacy);check(!legacy&&saved(result)==bytes,"exact reopen");return result;}
unsigned mid(Material m){return static_cast<unsigned>(m);}
struct UnionFind {
    std::vector<int> parent;
    explicit UnionFind(int len):parent(len){std::iota(parent.begin(),parent.end(),0);}
    int root(int p){while(parent[p]!=p){parent[p]=parent[parent[p]];p=parent[p];}return p;}
    void join(int a,int b){parent[root(a)]=root(b);}
};
// Separate top-connectivity algorithm: label by union of adjacent empty
// cells, then compare each label with one exterior sentinel. No report
// routine is used to obtain the expected values.
std::vector<bool> accessible(const Section& s){
    const int W=s.width,H=s.height,N=W*H; UnionFind forest(N+1);
    for(int i=0;i<N;++i)if(s.cells[i]==Material::Empty){
        if(i<W)forest.join(i,N);
        if(i%W&&s.cells[i-1]==Material::Empty)forest.join(i,i-1);
        if(i>=W&&s.cells[i-W]==Material::Empty)forest.join(i,i-W);
    }
    std::vector<bool> result(N);
    for(int i=0;i<N;++i)result[i]=s.cells[i]==Material::Empty&&forest.root(i)==forest.root(N);
    return result;
}
struct Counts6 {FilmOrigins origins{};Counts present{},removed{};uint64_t newFilm=0,unreachable=0;};
Counts6 expected(const Section& original,const Section& etched,const Section& current,FeatureWindow w){
    Counts6 answer;
    const auto was=accessible(original),now=accessible(etched);
    for(int y=0;y<original.height;++y)for(int x=w.begin;x<w.end;++x){
        const auto j=y*original.width+x;
        auto before=original.cells[j],after=etched.cells[j],live=current.cells[j];
        ++answer.present[mid(live)];
        const bool removed=before!=after;
        if(removed)++answer.removed[mid(before)];
        const bool made=after==Material::Empty&&live==Material::Film;
        answer.newFilm+=made;answer.unreachable+=made&&!now[j];
        if(removed){answer.origins.removedStillEmpty+=live==Material::Empty;answer.origins.removedRefilled+=made;}
        if(before==Material::Empty){
            answer.origins.originalOpenFilm+=made&&was[j];
            answer.origins.originalEnclosedFilm+=made&&!was[j];
            answer.origins.originalEnclosedOpened+=!was[j]&&now[j];
            answer.origins.newlyOpenedFilm+=made&&!was[j]&&now[j];
        }
    }
    return answer;
}
bool equal(const WorkflowReadout& a,const WorkflowReadout& b){
    return a.window.begin==b.window.begin&&a.window.end==b.window.end&&
        a.present==b.present&&a.removed==b.removed&&a.newFilm==b.newFilm&&
        a.unreachableFilm==b.unreachableFilm&&a.columnsWithSubstrate==b.columnsWithSubstrate&&
        a.deepestRemovedCell==b.deepestRemovedCell&&a.interfaces==b.interfaces&&
        a.severity==b.severity&&a.origins==b.origins;
}
void checkView(ReadoutCache& cache,const Session& s){
    const auto bytes=saved(s);
    const auto& l=cache.live(s);
    check(l.diagnostics.occupancy==s.lab().section().count(),"stale or incorrect direct live occupancy");
    check(l.balanced&&s.lab().balanced(),"actual ledger must balance");
    const auto d=s.lab().diagnostics();
    check(l.diagnostics.severitySum==d.severitySum&&l.diagnostics.damagedCells==d.damagedCells&&
        l.diagnostics.referenceSeveritySum==d.referenceSeveritySum&&l.diagnostics.referenceDamagedCells==d.referenceDamagedCells,
        "cached severity from wrong document");
    const auto& actual=cache.workflow(s);
    if(!s.afterEtch()) check(actual.empty(),"old workflow rows leaked into fresh document");
    else {
        check(actual.size()==s.regions().size(),"wrong region count");
        const auto raw=s.workflow();
        for(unsigned i=0;i<actual.size();++i){
            auto a=s.regions()[i]; const auto oracle=expected(s.lab().reference(),s.afterEtch()->section(),s.lab().section(),a);
            const auto& r=actual[i];
            check(equal(r,raw[i]),"cache differs from unbuffered native report");
            check(r.window.begin==a.begin&&r.window.end==a.end,"stale windows");
            check(r.present==oracle.present&&r.removed==oracle.removed,"actual independent cell census");
            check(r.origins==oracle.origins,"independent connectivity-coordinate provenance");
            check(r.newFilm==oracle.newFilm&&r.unreachableFilm==oracle.unreachable,"independent film accessibility");
            check(r.origins.removedRefilled+r.origins.originalOpenFilm+r.origins.originalEnclosedFilm==r.newFilm,
                "film provenance partition");
            check(r.origins.newlyOpenedFilm<=r.origins.originalEnclosedOpened,"newly opened film subset");
            check(r.origins.removedStillEmpty+r.origins.removedRefilled==std::accumulate(r.removed.begin(),r.removed.end(),uint64_t{}),
                "removed-site partition");
            // The two shared presentation strings must describe this very row.
            std::ostringstream a1,a2;
            a1<<"["<<a.begin<<","<<a.end<<") Removed sites | still empty "<<oracle.origins.removedStillEmpty
              <<" | refilled by film "<<oracle.origins.removedRefilled<<" cells";
            a2<<"["<<a.begin<<","<<a.end<<") Original void | film open/enclosed "<<oracle.origins.originalOpenFilm
              <<"/"<<oracle.origins.originalEnclosedFilm<<" | newly opened "<<oracle.origins.originalEnclosedOpened<<" | film there "<<oracle.origins.newlyOpenedFilm;
            check(workflowLine(r,workflowRecess)==a1.str()&&workflowLine(r,workflowVoid)==a2.str(),"shared displayed provenance");
        }
    }
    check(saved(s)==bytes,"readout must not mutate persisted trial");
    ++views;
}
void prep(Session& s){
    check(s.select(Mode::ReferenceEtch),"ordinary fictional removal selection");
    for(unsigned j=0;j<3;++j)s.step();
    check(s.lab().ledger().acceptedEtch>0&&s.captureAfterEtch(),"real frozen removal");
    check(s.select(Mode::ReferenceDeposit),"ordinary fictional film selection");
    for(unsigned j=0;j<3;++j)s.step();
    check(s.lab().ledger().acceptedFilm>0&&s.lab().balanced(),"real film and balanced inventory");
}
void editWindows(ReadoutCache& cache,Session& s,std::vector<FeatureWindow> w){
    const auto prior=saved(s.lab());auto checkpoint=saved(*s.afterEtch());
    const auto &l=cache.live(s);(void)l;
    const auto rows=cache.workflowBuilds(),live=cache.liveBuilds();
    const auto old=s.regions();const bool changed=!sameWindows(old,w);
    check(s.setRegions(w),"valid region selection");
    checkView(cache,s);
    check(cache.liveBuilds()==live&&cache.workflowBuilds()==rows+changed,"region-only cache invalidation exact");
    check(saved(s.lab())==prior&&saved(*s.afterEtch())==checkpoint,"region edits cannot change actual or checkpoint grids");
}
}
int main(){try{
    Session a,b,fresh;
    check(a.authorGallery(examples::GalleryDrawing{{8,4,2,true},{6,5,4,false}}),"actual authored gallery");
    b.sample(Sample::SiCDamaged);
    prep(a);prep(b);
    check(a.lab().tick()==b.lab().tick()&&a.afterEtch()->tick()==b.afterEtch()->tick(),"equal-turn independent documents");
    check(a.lab().reference()!=b.lab().reference()&&a.lab().reference().damage.empty()&&!b.lab().reference().damage.empty(),
        "distinct actual reference geometry and severity");
    ReadoutCache cache;
    for(unsigned i=0;i<8;++i){
        // Actual different documents, equal ticks, repeated same view, and
        // no-checkpoint editor. A cache keyed only on ticks cannot survive.
        for(Session* doc:{&a,&b,&fresh}){
            const auto lb=cache.liveBuilds(),wb=cache.workflowBuilds();
            checkView(cache,*doc);
            check(cache.liveBuilds()==lb+1&&cache.workflowBuilds()==wb+1,"document or checkpoint switch must rebuild");
            checkView(cache,*doc);
            check(cache.liveBuilds()==lb+1&&cache.workflowBuilds()==wb+1,"unchanged repaint must reuse");
        }
    }
    for(Session* doc:{&a,&b}){
        checkView(cache,*doc);
        const auto W=doc->lab().reference().width;
        editWindows(cache,*doc,{{0,W}});
        auto whole=cache.workflow(*doc).front(); // copy before switching view
        for(const int x:{1,W/2,W-1}){
            editWindows(cache,*doc,{{0,x},{x,W}});
            FilmOrigins o{};Counts p{},r{};
            for(const auto& part:cache.workflow(*doc)){
                auto const& f=part.origins;
                o.removedStillEmpty+=f.removedStillEmpty;o.removedRefilled+=f.removedRefilled;
                o.originalOpenFilm+=f.originalOpenFilm;o.originalEnclosedFilm+=f.originalEnclosedFilm;
                o.originalEnclosedOpened+=f.originalEnclosedOpened;o.newlyOpenedFilm+=f.newlyOpenedFilm;
                for(unsigned i=0;i<p.size();++i){p[i]+=part.present[i];r[i]+=part.removed[i];}
            }
            check(o==whole.origins&&p==whole.present&&r==whole.removed,"disjoint split must exactly conserve selected census");
        }
        // Gapped windows must classify access across whole geometry, not
        // pretend their missing neighbouring columns are exterior boundaries.
        auto gapped=std::vector<FeatureWindow>{{0,W/4},{W/2,W-1}};
        editWindows(cache,*doc,gapped);editWindows(cache,*doc,gapped);
        auto bytes=saved(*doc);auto lb=cache.liveBuilds(),wb=cache.workflowBuilds();
        check(!doc->setRegions({{0,W/2+1},{W/2,W}})&&saved(*doc)==bytes,"overlap edit atomic");
        checkView(cache,*doc);check(cache.liveBuilds()==lb&&cache.workflowBuilds()==wb,"refusal cannot invalidate");
        std::ostringstream oldReport;writeWorkflowReport(*doc,oldReport);
        auto again=reopened(*doc);checkView(cache,again);
        check(cache.liveBuilds()==lb+1&&cache.workflowBuilds()==wb+1,"same-turn persisted identity fresh");
        std::ostringstream reopenedReport;writeWorkflowReport(again,reopenedReport);
        check(oldReport.str()==reopenedReport.str(),"identical saved report after region reopen");
        doc->step();again.step();
        check(saved(*doc)==saved(again),"same next committed turn after inspection/reopen");
        checkView(cache,*doc);checkView(cache,again);
        std::cout<<"  width "<<W<<" before-film removed "<<whole.origins.removedStillEmpty+whole.origins.removedRefilled
                 <<" refilled "<<whole.origins.removedRefilled<<" original-open film "<<whole.origins.originalOpenFilm
                 <<" enclosed-new "<<whole.origins.originalEnclosedOpened<<" film there "<<whole.origins.newlyOpenedFilm<<"\n";
    }
    std::cout<<"Interleaved report QA PASS "<<checks<<" checks over "<<views<<" views; builds "<<cache.liveBuilds()
        <<"/"<<cache.workflowBuilds()<<". No GUI/render claim.\n";
}catch(const std::exception& err){std::cerr<<"FAIL "<<checks<<": "<<err.what()<<"\n";return 1;} }

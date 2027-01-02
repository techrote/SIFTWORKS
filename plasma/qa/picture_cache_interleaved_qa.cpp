// SPDX-License-Identifier: GPL-3.0-only
// Independent interleaving QA for fictional palette-picture display caches.
// No physical process interpretation, calibration, recipes or equipment advice.
#include "app/picture_change_inspection.hpp"
#include "app/film_patch_inspection.hpp"
#include "app/paired_picture_inspection.hpp"
#include <algorithm>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
using M=Material;
unsigned checks=0,views=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream out;s.save(out);return out.str();}
Session restored(const std::string& saved){std::istringstream in(saved);bool legacy=true;auto s=Session::load(in,legacy);check(!legacy&&bytes(s)==saved,"exact modern reopen");return s;}
bool selected(const std::vector<FeatureWindow>& w,int x){return std::any_of(w.begin(),w.end(),[=](auto r){return x>=r.begin&&x<r.end;});}
PictureChangeClass classify(M before,M now){
    if(before==now)return PictureChangeClass::Unchanged;
    if(now==M::Empty)return PictureChangeClass::Removed;
    if(before==M::Empty)return PictureChangeClass::Added;
    return PictureChangeClass::Replaced;
}
PairPlan planFor(const Session& s){
    const int w=s.lab().reference().width,span=w/4;
    return {{0,span},{w-span,w},PairOrientation::Reflected};
}
struct CacheSet {
    PictureChangeInspection change;
    FilmPatchInspection film;
    PairedPictureInspection pair;
    Lab::Revision last;
    std::vector<FeatureWindow> lastWindows;
    explicit CacheSet(const Session& s){
        change.toggle();film.toggle();
        check(pair.configure(s,planFor(s)),"explicit picture pair");
    }
    // independent direct per-cell oracle, no lower-view method used to derive
    // expected observations. Counts for all three views must agree despite their
    // different selected intervals, including reflected pair coordinates.
    void inspect(const Session& s){
        ++views;const auto saved=bytes(s);
        const auto& a=s.lab().reference();const auto& b=s.lab().section();
        auto w=s.regions();if(w.empty())w={{0,b.width}};
        const auto rev=s.lab().revision();
        const bool changed=!last||last!=rev||!sameWindows(lastWindows,w);
        const bool pairChanged=last&&last!=rev;
        const auto cb=change.builds(),fb=film.builds(),pb=pair.builds();
        const auto* c=change.view(s);
        const auto* f=film.view(s);
        const auto* p=pair.view(s);
        check(c&&f&&p,"all three independent read-only views");
        check(change.builds()==cb+changed&&film.builds()==fb+changed&&pair.builds()==pb+pairChanged,
              "independent revision and window keys, exactly one cold rebuild");
        check(c->committedEntries==s.lab().history().size()&&f->committedEntries==c->committedEntries&&p->committedEntries==c->committedEntries,
              "committed provenance agrees");
        const bool pending=s.pendingSurface()!=nullptr;
        check(c->pendingSurface==pending&&f->pendingSurface==pending&&p->pendingSurface==pending,"dynamic pending badge across all views");
        std::array<std::uint64_t,4> count{};
        std::set<unsigned> visible;
        std::uint64_t clipFilm=0,clipSame=0,clipNew=0;
        for(int y=0;y<b.height;++y)for(int x=0;x<b.width;++x){
            const auto i=std::size_t(y)*b.width+x;
            const auto expected=selected(w,x)?classify(a.cells[i],b.cells[i]):PictureChangeClass::Unchanged;
            check(change.classification(i)==expected,"selected-window full grid changed class");
            ++count[unsigned(expected)];
            const auto* g=change.groupAt(x,y);
            check(bool(g)==(expected!=PictureChangeClass::Unchanged),"group hover visible exactly for changed selected cells");
            if(g)visible.insert(g->id);
            check(bool(f->labels[i])==(b.cells[i]==M::Film),"Film view full-grid labelled iff Film colour");
            if(selected(w,x)&&b.cells[i]==M::Film){
                ++clipFilm;if(a.cells[i]==M::Film)++clipSame;else ++clipNew;
            }
        }
        std::uint64_t actualChanges=0,actualFilm=0,actualSame=0;
        for(auto& r:c->regions)actualChanges+=r.changed;
        for(auto& r:f->regions){actualFilm+=r.cells;actualSame+=r.alsoInReference;}
        check(actualChanges==count[1]+count[2]+count[3]&&change.visibleGroups()==visible.size(),"clip total and unique groups");
        check(actualFilm==clipFilm&&actualSame==clipSame&&actualFilm-actualSame==clipNew,"Film clipped origin-coordinate census");
        check(clipNew<=actualChanges,"cross-view changed Film coordinates included in change census");
        check(change.summary().find("groups in windows "+std::to_string(visible.size()))!=std::string::npos,"summary exact group count");
        check((change.summary().find("pending excluded")!=std::string::npos)==pending,"summary pending badge exact");
        std::array<std::uint64_t,4> eq{},ch{};
        for(int y=0;y<p->height;++y)for(int x=0;x<p->width;++x){
            const int lx=p->left.begin+x,rx=p->right.end-1-x;
            const auto i=std::size_t(y)*b.width+lx,j=std::size_t(y)*b.width+rx,k=std::size_t(y)*p->width+x;
            const bool o=a.cells[i]==a.cells[j],n=b.cells[i]==b.cells[j];
            const auto cls=o?(n?PairEquality::EqualBoth:PairEquality::ReferenceEqualOnly):(n?PairEquality::CurrentEqualOnly:PairEquality::DifferentBoth);
            const bool l=a.cells[i]!=b.cells[i],r=a.cells[j]!=b.cells[j];
            ++eq[unsigned(cls)];++ch[unsigned(l)+2*unsigned(r)];
            check(p->pairs[k]==PairedPixel{cls,l,r},"independent reflected pair flags");
            const auto lc=PairedPictureInspection::coordinateAt(*p,lx,y),rc=PairedPictureInspection::coordinateAt(*p,rx,y);
            check(lc&&rc&&lc->index==k&&rc->index==k&&lc->rightX==rx&&rc->leftX==lx,"reflected hover shared coordinate");
            if(selected(w,lx))check((change.classification(i)!=PictureChangeClass::Unchanged)==l,"pair left flag and selected change agree");
            if(selected(w,rx))check((change.classification(j)!=PictureChangeClass::Unchanged)==r,"pair right flag and selected change agree");
        }
        check(eq==p->equality&&ch==p->changed,"independent pair census");
        check(bytes(s)==saved,"all three observers byte-exact read-only");
        check(change.view(s)==c&&film.view(s)==f&&pair.view(s)==p&&change.builds()==cb+changed&&film.builds()==fb+changed&&pair.builds()==pb+pairChanged,
              "warm repaint across all views");
        last=rev;lastWindows=w;
    }
};
}
int main()try{
    Session base;
    const auto initial=bytes(base);
    CacheSet cache(base);
    cache.inspect(base);
    const int W=base.lab().section().width;
    const auto rev=base.lab().revision();
    check(base.setRegions({{0,2},{W/2,W/2+3},{W-3,W}}),"gapped windows on same image");
    check(base.lab().revision()==rev,"window changes preserve committed image identity");
    cache.inspect(base);
    const auto gapped=bytes(base);
    check(!base.setRegions({{0,3},{2,4}})&&bytes(base)==gapped,"rejected overlap preserves observation state");
    cache.inspect(base);
    check(base.setRegions({{0,W}}),"restore whole window");cache.inspect(base);
    check(base.lab().revision()==rev,"ABA window edit preserves committed image identity");
    auto a=restored(initial),b=restored(initial);
    check(a.select(Mode::ReferenceDeposit)&&b.select(Mode::ReferenceEtch),"ordinary fictional game actions");
    a.step();b.step();
    check(a.lab().tick()==b.lab().tick()&&a.lab().reference()==b.lab().reference()&&a.lab().section()!=b.lab().section()&&
          a.lab().revision()!=b.lab().revision(),"same tick, same original, different actual committed pictures");
    const auto aBytes=bytes(a),bBytes=bytes(b);
    cache.inspect(a);cache.inspect(b);cache.inspect(a);
    const auto aRev=a.lab().revision();
    check(a.setRegions({{0,2},{W/2,W/2+3},{W-3,W}}),"different windows on same changed picture");
    check(a.lab().revision()==aRev,"window-only edit retains changed picture identity");
    cache.inspect(a);
    const auto aClip=bytes(a);
    cache.inspect(b);cache.inspect(a);
    auto persisted=restored(aBytes);check(persisted.lab().revision()!=a.lab().revision(),"new reopen identity");
    cache.inspect(persisted);cache.inspect(b);cache.inspect(a);
    check(bytes(a)==aClip&&bytes(b)==bBytes&&bytes(persisted)==aBytes,"branch observers never alter either branch or original save");
    // Pending changes preserve committed grid identity in the same session.
    // Save a staged checkpoint, switch to a separate reopened fresh session,
    // then switch back; verify actual continuation equals exact reopen.
    Session p;p.sample(Sample::Coating);check(p.select(Mode::ALD),"existing fictional staged preview");
    CacheSet pending(p);const auto p0Bytes=bytes(p);const auto p0Rev=p.lab().revision();
    auto p0=restored(p0Bytes);
    pending.inspect(p);
    unsigned pendingSteps=0;
    std::string stageSave;
    do{
        p.step();
        if(p.pendingSurface()){
            ++pendingSteps;
            check(p.lab().revision()==p0Rev&&p.lab().section()==p0.lab().section(),"proposal not committed and same identity");
            pending.inspect(p);
            if(pendingSteps==2){stageSave=bytes(p);pending.inspect(p0);pending.inspect(p);}
        }
    }while(p.pendingSurface()&&pendingSteps<4);
    check(pendingSteps==3&&!p.pendingSurface()&&p.lab().section()!=p0.lab().section(),"three observed pending states then actual distinct commit");
    pending.inspect(p);pending.inspect(p0);pending.inspect(p);
    auto resume=restored(stageSave);pending.inspect(resume);
    for(unsigned i=0;i<4&&resume.pendingSurface();++i){resume.step();pending.inspect(resume);}
    check(bytes(resume)==bytes(p),"pending reopen ordinary continuation exact");
    pending.inspect(p0);
    check(bytes(p0)==p0Bytes,"inactive branch never mutated by shared observers");
    std::cout<<"Fictional three-view cache interleaving PASS "<<checks<<" assertions, "<<views<<" inspections; "
             <<"same-tick divergent branches, shared-revision different windows, pending badge without rebuild, atomic commit and reopen.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<checks<<": "<<e.what()<<'\n';return 1;}

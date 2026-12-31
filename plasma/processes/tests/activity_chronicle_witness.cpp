// SPDX-License-Identifier: GPL-3.0-only
#include "../activity_chronicle.hpp"
#include <iostream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void chk(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
ActivityChronicle verify(const Session& s){
    auto saved=bytes(s);
    auto o=observeActivity(s);
    chk(bytes(s)==saved,"observation mutated session");
    auto& h=s.lab().history();
    chk(o.committedEntries==h.size()&&o.committedEntries==s.lab().tick(),"actual committed index");
    chk(o.selected==s.mode(),"selection separate");
    std::size_t i=0;
    std::uint64_t emitted=0,removed=0,added=0,escaped=0,blocked=0,rejected=0,a=0;
    for(const auto& row:o.spans){
        chk(row.first==i&&row.end>i&&row.end<=h.size(),"contiguous nonempty span");
        ActivityTotals oracle{};
        for(;i<row.end;++i){
            const auto& e=h[i];
            const auto& d=e.delta;
            oracle.emitted+=d.emitted;oracle.removed+=d.etched;oracle.added+=d.deposited;
            oracle.escaped+=d.escaped;oracle.blocked+=d.blocked;oracle.rejected+=d.rejected;
            oracle.issuedA+=e.emittedA;oracle.activatedA+=e.activatedA;oracle.emittingEntries+=(d.emitted!=0||e.emittedA!=0);
            if(auto cp=s.afterEtch())chk((i<cp->history().size())==(row.side==BookmarkSide::CapturedPrefix),"checkpoint boundary");
            else chk(row.side==BookmarkSide::Unbookmarked,"no invented bookmark");
        }
        chk(row.totals==oracle,"exact independent per-entry sums");
        chk(oracle.emitted==oracle.removed+oracle.added+oracle.escaped+oracle.blocked+oracle.rejected,"balanced row");
        emitted+=oracle.emitted;removed+=oracle.removed;added+=oracle.added;
        escaped+=oracle.escaped;blocked+=oracle.blocked;rejected+=oracle.rejected;a+=oracle.issuedA;
    }
    const auto& l=s.lab().ledger();
    chk(i==h.size()&&emitted==l.emittedEtch+l.emittedFilm&&removed==l.acceptedEtch&&added==l.acceptedFilm&&
        escaped==l.escaped&&blocked==l.blocked&&rejected==l.rejected,"exact aggregate and ledger");
    chk(a==12000-s.lab().surfaceRemainingA()&&s.lab().balanced(),"separate committed A and ledger");
    return o;
}
void exactReopen(const Session& s){
    auto before=bytes(s);std::istringstream in(before);bool legacy=true;auto r=Session::load(in,legacy);
    chk(!legacy&&before==bytes(r),"exact save and reopen");
    auto a=verify(s),b=verify(r);
    chk(a.spans==b.spans&&a.capturedEntries==b.capturedEntries&&a.pendingSurface==b.pendingSurface,"exact observation after reopen");
}
using K=ActivityKind;
void expected(const ActivityChronicle& o,std::initializer_list<K> k){
    chk(o.spans.size()==k.size(),"span count");auto i=o.spans.begin();
    for(auto kind:k){chk(i->kind==kind,"ordered evidence family");++i;}
}
}
int main(){try{
    Session s;
    chk(verify(s).spans.empty(),"fresh session no claimed history");
    chk(s.select(Mode::ReferenceDeposit),"select only");
    chk(verify(s).spans.empty(),"selection alone not history");
    chk(s.knob(0,0),"source disabled");s.step();s.step();
    auto v=verify(s);expected(v,{K::NoEmission});chk(v.spans[0].end==2&&!v.spans[0].totals.emittingEntries,"zero entries not execution");
    chk(s.knob(0,70),"source on virtual test");s.step();s.step();
    chk(s.select(Mode::ReferenceEtch),"ordinary removal choice");s.step();s.step();
    chk(s.select(Mode::ReferenceDeposit),"return to addition");s.step();
    v=verify(s);expected(v,{K::NoEmission,K::Addition,K::Removal,K::Addition});
    chk(v.spans[1].totals.added>0&&v.spans[2].totals.removed>0&&v.spans[3].totals.added>0,"actual geometry changed both ways");
    const auto prior=v.spans;chk(s.select(Mode::CobraICP),"different selection");
    chk(verify(s).spans==prior,"selection cannot assign prior names");
    exactReopen(s);s.reset();chk(verify(s).spans.empty(),"reset cleans chronology");

    Session bookmark;bookmark.sample(Sample::SealedMesa);
    chk(bookmark.select(Mode::ReferenceEtch),"virtual sealed control");bookmark.step();
    chk(bookmark.captureAfterEtch(),"explicit checkpoint");
    chk(bookmark.select(Mode::ReferenceDeposit)&&bookmark.knob(0,0),"zero after capture");bookmark.step();
    auto b=verify(bookmark);expected(b,{K::Removal,K::NoEmission});
    chk(b.capturedEntries==1&&b.spans[0].totals.emitted>0&&!b.spans[0].totals.removed,"sealed attempts counted but not accepted");
    chk(b.spans[0].side==BookmarkSide::CapturedPrefix&&b.spans[1].side==BookmarkSide::FollowingCapture,"boundary authoritative");
    chk(bookmark.knob(0,70),"enable virtual addition");bookmark.step();
    expected(verify(bookmark),{K::Removal,K::NoEmission,K::Addition});exactReopen(bookmark);

    Session cycle;cycle.sample(Sample::Coating);
    chk(cycle.select(Mode::ALD),"cycle choice");
    cycle.step();auto pending=verify(cycle);
    chk(pending.pendingSurface&&pending.spans.empty(),"pending phase no commit");exactReopen(cycle);
    cycle.step();cycle.step();cycle.step();
    auto c=verify(cycle);expected(c,{K::SurfaceCommit});chk(!c.pendingSurface&&c.spans[0].totals.added>0&&c.spans[0].totals.issuedA>0,"atomic cycle credited");
    exactReopen(cycle);

    Session other;other.sample(Sample::Trench);chk(other.select(Mode::CyclicDRIE),"cyclic example choice");
    for(int i=0;i<12;i++)other.step();
    auto d=verify(other);expected(d,{K::Addition,K::Removal});
    chk(d.spans[0].totals.added>0&&d.spans[1].totals.removed>0,"non-monotone history uses general activity");
    exactReopen(other);
    Session growing;growing.sample(Sample::Nano);growing.step();growing.step();expected(verify(growing),{K::PatternedGrowth});exactReopen(growing);
    Session exchange;exchange.sample(Sample::Beam);exchange.step();expected(verify(exchange),{K::ExchangeRemoval});exactReopen(exchange);
    exchange.reset();chk(exchange.select(Mode::BeamDeposit),"transfer from reset");exchange.step();expected(verify(exchange),{K::ExchangeAddition});exactReopen(exchange);
    std::cout<<"Virtual activity chronicle PASS "<<checks<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}

// SPDX-License-Identifier: GPL-3.0-only
#include "processes/beam_exchange.hpp"
#include "app/session.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::processes;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void ck(bool b,const char* s){++checks;if(!b)throw std::runtime_error(s);}
constexpr unsigned film=static_cast<unsigned>(Material::Film);
constexpr unsigned empty=static_cast<unsigned>(Material::Empty);
Section shape(bool occluded){
    Section s{7,6,"QA asymmetric stepped pocket",std::vector<Material>(42,Material::Empty),
        std::vector<std::uint8_t>(42,0)};
    s.cells[1*7+2]=occluded?Material::Mask:Material::SiC;
    if(!occluded)s.damage[1*7+2]=73;
    s.cells[2*7+2]=Material::InP;s.damage[2*7+2]=39;
    s.cells[5*7+0]=Material::Film;s.damage[5*7+0]=11;
    return s;
}
Section mirror(Section s){
    for(int y=0;y<s.height;++y){
        std::reverse(s.cells.begin()+y*s.width,s.cells.begin()+(y+1)*s.width);
        if(!s.damage.empty())std::reverse(s.damage.begin()+y*s.width,s.damage.begin()+(y+1)*s.width);
    }return s;
}
std::vector<unsigned> donor(int x,unsigned units=1){
    std::vector<unsigned> v(7,0);v.at(x)=units;return v;
}
std::uint64_t sum(const std::vector<unsigned>& x){
    return std::accumulate(x.begin(),x.end(),std::uint64_t{0});
}
std::string saved(const Session& s){std::ostringstream out;s.save(out);return out.str();}
}
int main(){try{
    const auto occluded=shape(true), open=shape(false);
    const BeamControls right{true,true,true,2}, left{true,true,true,-2};
    // Only launch x=1 has donor: at row 2 the staircase hits (2,1)
    // before (2,2). A mask there must shadow the sample behind.
    BeamExchange blocked(occluded,BeamMode::TargetTransfer,7,donor(1));
    blocked.advance(7,right);
    ck(blocked.section()==occluded,"side mask must block before deeper sample");
    ck(blocked.ledger().targetReleased==1&&blocked.ledger().blocked==1
       &&blocked.ledger().targetEmpty==6&&blocked.ledger().deposited==0&&blocked.balanced(),
       "shadow ledger: consumed donor but no sample film");
    BeamExchange exposed(open,BeamMode::TargetTransfer,7,donor(1));
    exposed.advance(7,right);
    auto expected=open;expected.cells[1*7+1]=Material::Film;
    ck(exposed.section()==expected,"one exact face-adjacent film cell");
    ck(exposed.section().count()[film]==open.count()[film]+1
        &&exposed.ledger().deposited==1&&exposed.ledger().targetReleased==1
        &&exposed.ledger().targetEmpty==6&&sum(exposed.target())==0&&exposed.balanced(),
        "film census independent of existing film");
    ck(exposed.section().damage==open.damage&&exposed.ledger().removed==0,
       "transfer cannot borrow sample stock or repaint severity");
    BeamExchange reflected(mirror(open),BeamMode::TargetTransfer,7,donor(5));
    reflected.advance(7,left);
    ck(reflected.section()==mirror(expected)&&reflected.ledger()==exposed.ledger()
       &&reflected.balanced(),"signed tilt reflection with one active donor");
    // Removal launches columns 0 and 1. x=0 escapes; x=1 encounters the
    // same side obstruction before deeper material, so the comparison is exact.
    BeamExchange etchBlocked(occluded,BeamMode::Removal,2);
    etchBlocked.advance(2,right);
    ck(etchBlocked.section()==occluded&&etchBlocked.ledger().blocked==1
       &&etchBlocked.ledger().escaped==1&&etchBlocked.balanced(),"side mask preserves hidden cell");
    BeamExchange etchOpen(open,BeamMode::Removal,2);
    etchOpen.advance(2,right);
    auto removed=open;removed.cells[1*7+2]=Material::Empty;removed.damage[1*7+2]=0;
    ck(etchOpen.section()==removed&&etchOpen.ledger().removed==1&&etchOpen.ledger().escaped==1
       &&etchOpen.balanced(),"first side contact etches exactly one material and clears its damage");
    ck(etchOpen.section().damageAt(2,2)==39&&etchOpen.section().damageAt(0,5)==11,
       "hidden and unrelated severity preserved");
    BeamExchange wall(open,BeamMode::TargetTransfer,7,donor(6));
    wall.advance(7,right);
    ck(wall.section()==open&&wall.ledger().wall==1&&wall.ledger().targetReleased==1
       &&wall.ledger().targetEmpty==6&&wall.balanced(),"boundary loss consumes real donor without film");
    BeamExchange away(open,BeamMode::TargetTransfer,7,donor(1));
    away.advance(7,{true,true,false,2});
    ck(away.section()==open&&away.ledger().wall==1&&away.ledger().targetReleased==1&&away.balanced(),
       "sample misorientation does not erase donor loss");
    // Repeated turns, and an interleaved source/target switch. The source-off
    // step must not advance the distribution; target-off still consumes a packet.
    BeamExchange switched(open,BeamMode::TargetTransfer,14,donor(1,2));
    switched.advance(1,{true,false,true,2});
    const auto afterOff=switched.ledger();
    switched.advance(100,{false,true,true,2});
    ck(switched.ledger()==afterOff&&switched.remaining()==13&&switched.section()==open
       &&sum(switched.target())==2&&switched.balanced(),"source-off retains cursor, target-off spends only source");
    switched.advance(1,right);
    ck(switched.section()==expected&&switched.ledger().targetReleased==1&&sum(switched.target())==1,
       "cursor resumed at active column after source-off");
    auto resumed=switched;
    for(unsigned i=0;i<12;++i){switched.advance(1,right);ck(switched.balanced(),"per-packet balance");}
    resumed.advance(12,right);
    ck(switched.section()==resumed.section()&&switched.target()==resumed.target()
       &&switched.ledger()==resumed.ledger()&&switched.remaining()==0,"split/copy equivalence");
    ck(switched.ledger().targetReleased==2&&switched.ledger().deposited==2
       &&switched.ledger().targetOff==1&&switched.ledger().targetEmpty==11
       &&switched.section().count()[film]==open.count()[film]+2,"repeat growth and exhausted sparse donor");
    // All-zero donor with large source crosses the per-call cap; no target
    // material is invented even when source is available and sample accessible.
    BeamExchange absent(open,BeamMode::TargetTransfer,4103,std::vector<unsigned>(7,0));
    absent.advance(5000,right);
    ck(absent.ledger().issued==4096&&absent.remaining()==7&&absent.section()==open&&absent.balanced(),
       "bounded per-call advance with no donor");
    absent.advance(5000,right);absent.advance(5000,right);
    ck(absent.ledger().targetEmpty==4103&&absent.ledger().targetReleased==0
       &&absent.ledger().deposited==0&&absent.remaining()==0&&absent.section()==open&&absent.balanced(),
       "no film without donor, even across finite source exhaustion");
    const auto before=exposed.ledger();bool rejected=false;
    try{exposed.advance(1,{true,true,true,-3});}catch(const std::invalid_argument&){rejected=true;}
    ck(rejected&&exposed.ledger()==before&&exposed.section()==expected,"invalid tilt is atomic");
    // Canonical Nano specimen replacement invalidates old ownership and history,
    // even when the next specimen has matching width and height.
    Session session;session.sample(Sample::Nano);session.knob(0,100);session.step();
    ck(session.nanoGrowth()&&session.nanoGrowth()->ledger().deposited>0,"first specimen has owned growth");
    session.sample(Sample::NanoUnseeded);
    ck(session.mode()==Mode::NanoCVD&&session.nanoGrowth()&&session.nanoGrowth()->seeds().empty()
       &&session.lab().tick()==0&&session.lab().filmRemaining()==600
       &&session.lab().section()==session.lab().reference(),"same-shape new unseeded specimen resets ownership");
    session.step();
    ck(session.nanoGrowth()->ledger().emitted==20&&session.nanoGrowth()->ledger().deposited==0
       &&session.lab().section()==session.lab().reference()&&session.lab().balanced(),
       "unseeded session cannot inherit old seed owners");
    auto bytes=saved(session);std::istringstream in(bytes);bool legacy=true;auto reopened=Session::load(in,legacy);
    ck(!legacy&&saved(reopened)==bytes&&reopened.nanoGrowth()->seeds().empty(),"unseeded consumed-stock roundtrip");
    reopened.sample(Sample::Nano);reopened.step();
    Session fresh;fresh.sample(Sample::Nano);fresh.knob(0,100);fresh.step();
    ck(saved(reopened)==saved(fresh),"reseeded specimen deterministic independently of old consumed-stock history");
    std::cout<<checks<<" checks; sparse donor exact side contact and reflection, boundary/shadow, depleted source/donor, canonical specimen replacement PASS\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

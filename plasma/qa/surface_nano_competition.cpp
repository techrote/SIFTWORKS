// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include "processes/nanogrowth.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks{};
void verify(bool b,const char* label){if(!b)throw std::runtime_error(label);++checks;}
template<class T> std::string saved(const T& v){std::ostringstream out;v.save(out);return out.str();}
Session reopen(const Session& s){std::istringstream i(saved(s));bool legacy=true;auto a=Session::load(i,legacy);verify(!legacy&&saved(a)==saved(s),"exact reopened session");return a;}
template<class F> void refuses(F f,const char* label){bool b=false;try{f();}catch(const std::exception&){b=true;}verify(b,label);}
Section neck(unsigned dim=9){
    Section s{static_cast<int>(dim),8,"Growth access competition",std::vector<Material>(dim*8,Material::Mask),std::vector<std::uint8_t>(dim*8,0)};
    auto set=[&](unsigned x,unsigned y,Material m){s.cells[y*dim+x]=m;};
    for(unsigned y=0;y<2;++y)for(unsigned x=0;x<dim;++x)set(x,y,Material::Empty);
    set(4,2,Material::Empty);
    for(unsigned y=3;y<=6;++y)for(unsigned x=1;x+1<dim;++x)set(x,y,Material::Empty);
    set(4,4,Material::Si);set(2,6,Material::Si);s.damage[6*dim+2]=152;
    return s;
}
void countOwned(const NanoGrowth& n){
    std::vector<unsigned> totals(n.seeds().size());
    for(std::size_t i=0;i<n.owners().size();++i){
        auto owner=n.owners()[i];
        if(owner>=0){
            if(static_cast<std::size_t>(owner)>=totals.size()||n.section().cells[i]!=Material::Film||n.reference().cells[i]!=Material::Empty)
                throw std::runtime_error("ownership or stock overwrite");
            ++totals[owner];
        }else if(n.reference().cells[i]!=n.section().cells[i])throw std::runtime_error("unowned modification");
    }
    auto m=n.metrics();for(std::size_t i=0;i<m.size();++i)verify(totals[i]==m[i].occupied,"each owner matches film census");
    verify(n.balanced()&&n.section().damage==n.reference().damage,"finite stock and severity retained");
}
}
int main()try{
    // Surface A and B limits are independent. Completing a staged transaction
    // with very little B must never emit or create film beyond that inventory.
    auto tiny=Section{3,5,"Finite B boundary",std::vector<Material>(15,Material::Empty),std::vector<std::uint8_t>(15,0)};
    for(unsigned i=9;i<15;++i)tiny.cells[i]=Material::SiC;
    tiny.damage[9]=211;
    Lab l(tiny,42,30,2);
    SurfaceTransaction t(l,512,512);
    auto initial=saved(l);
    refuses([&]{t.commit(l);},"unfinished cannot commit");
    verify(saved(l)==initial,"unfinished rejection preserves original");
    t.doseEnd(400);t.purge();t.doseEnd(400);t.purge();
    auto delta=t.commit(l);
    verify(delta.emitted==2&&delta.deposited==2&&l.filmRemaining()==0,"B cap exact");
    verify(l.surfaceCycles()==1&&l.surfaceRemainingA()==11600&&l.section().damage==tiny.damage&&l.balanced(),"A ledger separate, underlying severity retained");
    auto bytes=saved(l);
    refuses([&]{t.commit(l);},"same proposal double commit refused");
    verify(saved(l)==bytes,"double commit leaves exact bytes");
    std::istringstream i(bytes);auto loaded=Lab::load(i);
    verify(saved(loaded)==bytes&&loaded.filmRemaining()==0&&loaded.surfaceRemainingA()==11600,"scarce B history survives load");
    // Pending stages need to survive asymmetric doses, a paused source between
    // phases and moving a real Session out of a loader into its consumer.
    Session s;s.sample(Sample::Coating);s.select(Mode::ALD);s.knob(0,25);s.step();
    auto orig=s.lab().section();s.step();s.knob(0,0);
    auto zero=saved(s);s.step();verify(saved(s)==zero&&s.surfacePhase()==SurfacePhase::DoseB,"zero B pauses pending phase");
    auto r=reopen(s);Session m;m=std::move(r);s.knob(0,5);m.knob(0,5);s.step();m.step();
    verify(s.surfacePhase()==SurfacePhase::PurgeB&&saved(s)==saved(m)&&s.lab().section()==orig,"asymmetric B staged identically after move");
    verify(s.surfaceRemainingA()==11900&&s.surfaceRemainingB()==11980,"pending limits reflect independent actual doses");
    s.knob(0,0);m.knob(0,0);s.step();m.step();
    verify(saved(s)==saved(m)&&s.lab().balanced()&&s.lab().history().back().emittedA==100&&s.lab().ledger().emittedFilm==20,"zero-source purge commits only admitted doses");
    // Stage F deliberately competing sites: first site plugs the sole
    // accessible neck before the second can grow. Reversing order admits
    // exactly one chamber cell before closure: no stale reachability.
    auto specimen=neck();
    NanoGrowth one(specimen,{{4,4},{2,6}},8),reverse(specimen,{{2,6},{4,4}},8),
               control(specimen,{{2,6}},8);
    auto a=one.advance(1,NanoShape::Axial);
    verify(a.deposited==1&&one.section().at(4,3)==Material::Film,"first growth plugs sole neck");
    one.advance(7,NanoShape::Axial);reverse.advance(8,NanoShape::Axial);control.advance(8,NanoShape::Axial);
    verify(one.metrics()[0].occupied==4&&one.metrics()[1].occupied==0,"closed cavity loses all later access");
    verify(reverse.metrics()[0].occupied==1&&reverse.metrics()[1].occupied==4,"reverse order admits exactly one cavity event");
    verify(control.metrics()[0].occupied==3,"open neck control permits all three axial sites");
    verify(one.ledger().deposited==4&&one.ledger().unused==4&&reverse.ledger().deposited==5&&reverse.ledger().unused==3,"competition budget actual material");
    countOwned(one);countOwned(reverse);countOwned(control);
    NanoGrowth split(specimen,{{2,6},{4,4}},8);split.advance(1,NanoShape::Axial);auto copied=split;
    copied.advance(7,NanoShape::Axial);
    verify(copied.owners()==reverse.owners()&&copied.ledger()==reverse.ledger()&&copied.section()==reverse.section(),"interrupted copy preserves competition order");
    std::cout<<"Canonical scarce-dose and sequential seeded growth QA PASS "<<checks<<" checks; B=2, cavity sites=0/1/3 (neck-first/reversed/open).\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}


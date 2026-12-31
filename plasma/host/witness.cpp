// SPDX-License-Identifier: GPL-3.0-only
#include "model/lab.hpp"
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
namespace {
void check(bool v,const char* label){if(!v)throw std::runtime_error(label);std::cout<<"PASS "<<label<<"\n";}
std::string snapshot(const Lab& l){std::ostringstream o;l.save(o);return o.str();}
unsigned underMask(const Lab& l){
    unsigned n=0;
    for(int x=0;x<l.reference().width;x++)if(l.reference().at(x,18)==Material::Mask)
        for(int y=20;y<l.reference().height;y++)n+=l.section().at(x,y)==Material::Empty;
    return n;
}
void run(Lab& l,unsigned n,const SourceProfile& p){for(unsigned i=0;i<n;i++)l.step(p);}
}
int main(){
    try{
        Lab noSource, virgin;
        auto c=noSource.controls();c.source=0;noSource.setControls(c);
        for(int i=0;i<8;i++)noSource.step();
        check(noSource.section()==virgin.section()&&noSource.ledger()==Ledger{}&&noSource.balanced(),"zero source: no geometry or stock change");
        noSource.setControls(virgin.controls());noSource.step();virgin.step();
        check(noSource.section()==virgin.section()&&noSource.ledger()==virgin.ledger(),"zero source leaves transport RNG unchanged");

        auto sealed=inpRidge();for(int x=0;x<sealed.width;x++)sealed.cells[x]=Material::Mask;
        Lab closed(sealed);c=closed.controls();c.source=100;closed.setControls(c);
        SourceProfile straight;straight.directFraction=100;straight.directSpread=0;straight.etchYield.fill(100);
        straight.etchYield[0]=straight.etchYield[2]=0;
        run(closed,20,straight);
        check(closed.section()==sealed&&closed.ledger().blocked==2400&&closed.ledger().acceptedEtch==0&&closed.balanced(),"sealed mask intercepts every straight packet");

        Lab vertical,wide; c=vertical.controls();c.source=100;vertical.setControls(c);wide.setControls(c);
        SourceProfile spread=straight;spread.directSpread=100;
        auto start=std::chrono::steady_clock::now();run(vertical,40,straight);run(wide,40,spread);
        const auto micros=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
        auto v=vertical.diagnostics(),w=wide.diagnostics();
        std::cout<<"DIRECTIONAL packets="<<vertical.ledger().emittedEtch<<" accepted="<<vertical.ledger().acceptedEtch<<" under_mask="<<underMask(vertical)<<" max_top_recess="<<v.maxNetRecess<<"\n";
        std::cout<<"WIDE packets="<<wide.ledger().emittedEtch<<" accepted="<<wide.ledger().acceptedEtch<<" under_mask="<<underMask(wide)<<" max_top_recess="<<w.maxNetRecess<<" escaped="<<wide.ledger().escaped<<"\n";
        std::cout<<"combined CPU transport "<<micros<<" us (two tests, no rendering)\n";
        check(vertical.balanced()&&wide.balanced(),"directional/angled ledger equals material inventory");
        check(vertical.section()!=vertical.reference()&&vertical.ledger().acceptedEtch>0,"accessible material is genuinely removed");
        check(underMask(vertical)==0,"direct vertical rays preserve covered InP");
        check(underMask(wide)>0&&wide.section()!=vertical.section(),"angled rays change sidewall/undercut");

        auto before=vertical.section(); c.operation=Operation::Deposit;vertical.setControls(c);
        straight.depositYield=100;run(vertical,10,straight);
        check(vertical.balanced()&&vertical.ledger().acceptedFilm>0&&vertical.section()!=before&&vertical.section().count()[3]>0,"same etched specimen receives actual film");
        std::cout<<"DEPOSIT emitted="<<vertical.ledger().emittedFilm<<" film_cells="<<vertical.section().count()[3]<<"\n";
        auto saved=snapshot(vertical);std::istringstream in(saved);Lab restored=Lab::load(in);
        check(snapshot(restored)==saved,"exact snapshot round-trip includes controls, geometry, RNG, history");
        restored.step(straight);vertical.step(straight);
        check(snapshot(restored)==snapshot(vertical),"continued saved process exactly deterministic");
        restored.reset();check(restored.section()==restored.reference()&&restored.tick()==0&&restored.ledger()==Ledger{}&&restored.balanced(),"reset restores original specimen and counters");

        Lab small(inpRidge(),42,17,9);c.operation=Operation::Etch;small.setControls(c);
        small.step(straight);small.step(straight);
        check(small.etchRemaining()==0&&small.ledger().emittedEtch==17&&small.balanced(),"finite source exhausts exactly");
        c.operation=Operation::Deposit;small.setControls(c);small.step(straight);
        check(small.filmRemaining()==0&&small.ledger().emittedFilm==9&&small.balanced(),"separate film source exhausts exactly");
        bool rejected=false;try{std::istringstream bad(saved+"extra");(void)Lab::load(bad);}catch(const std::exception&){rejected=true;}
        check(rejected,"malformed snapshot rejected");
        auto old=small.controls();c.source=101;check(!small.setControls(c)&&small.controls()==old,"invalid control rejected atomically");
        bool invalid=false;straight.etchYield[2]=100;try{small.step(straight);}catch(const std::exception&){invalid=true;}
        check(invalid,"profile cannot etch protected mask");
        std::cout<<"Stage A host witness: all checks passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}

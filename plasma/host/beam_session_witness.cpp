// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
void require(bool b,const char* m){if(!b)throw std::runtime_error(m);}
Session reopen(const Session& s){std::ostringstream out;s.save(out);std::istringstream in(out.str());bool legacy=true;auto r=Session::load(in,legacy);require(!legacy,"session lost mode");return r;}
int main(){try{
    Session s;require(!s.select(Mode::BeamEtch),"wrong fixture admitted");
    s.sample(Sample::Beam);require(s.mode()==Mode::BeamEtch,"sample selection");
    require(s.knob(0,100)&&s.knob(1,75)&&s.knob(2,50),"normalized knobs");
    for(int i=0;i<4;i++)s.step();
    require(s.lab().ledger().acceptedEtch>0&&s.beamExchange()->ledger().blocked>0,"etch or shade absent");
    require(s.lab().balanced()&&s.beamExchange()->balanced(),"etch ledger failure");
    require(!s.select(Mode::BeamDeposit),"transition lost history");
    auto r=reopen(s);require(r.lab().section()==s.lab().section()&&r.beamExchange()->ledger()==s.beamExchange()->ledger(),"resume differs");
    s.step();r.step();require(r.lab().section()==s.lab().section(),"future replay differs");
    s.reset();require(s.select(Mode::BeamDeposit),"fresh mode transition");
    s.knob(0,100);s.knob(1,0);s.knob(2,50);s.step();
    require(s.beamExchange()->ledger().targetOff==24&&s.lab().section()==s.lab().reference(),"target-off control");
    s.knob(1,40);s.step();require(s.beamExchange()->ledger().wall==24,"misorientation control");
    s.knob(1,75);s.knob(2,100);for(int i=0;i<4;i++)s.step();
    s.knob(2,0);for(int i=0;i<4;i++)s.step();
    require(s.lab().ledger().acceptedFilm>0&&s.lab().ledger().acceptedEtch==0,"transfer absent/wrong direction");
    auto t=reopen(s);require(t.beamExchange()->target()==s.beamExchange()->target()&&t.beamExchange()->ledger()==s.beamExchange()->ledger(),"donor restore differs");
    t.knob(0,0);auto tick=t.lab().tick();t.step();require(t.lab().tick()==tick,"source off emitted");
    require(t.lab().balanced()&&t.beamExchange()->balanced(),"transfer ledger failure");
    require(t.lab().section()==t.beamExchange()->section(),"not canonical geometry");
    t.reset();require(t.select(Mode::CobraICP),"fresh exit blocked");
    std::cout<<"Canonical beam session PASS\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}

// SPDX-License-Identifier: GPL-3.0-only
#include "model/lab.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace sift::plasma;
namespace {
void section(const Section& s){
    const char key[]=".#MFSgAS";
    for(int y=0;y<s.height;y++){for(int x=0;x<s.width;x++)std::cout<<key[static_cast<unsigned>(s.at(x,y))];std::cout<<'\n';}
}
void status(const Lab& l){auto d=l.diagnostics();auto c=l.controls();auto x=l.ledger();
 std::cout<<"step "<<l.tick()<<" | "<<(c.operation==Operation::Etch?"etch":"deposit")<<" | source/bias/spread "<<c.source<<'/'<<c.bias<<'/'<<c.spread
    <<" | remaining etch/film "<<l.etchRemaining()<<'/'<<l.filmRemaining()<<" | etched "<<x.acceptedEtch<<" | film added "<<x.acceptedFilm
    <<" | lost/blocked/rejected "<<x.escaped<<'/'<<x.blocked<<'/'<<x.rejected<<" | max top recess/growth "<<d.maxNetRecess<<'/'<<d.maxNetGrowth
    <<" | balanced "<<l.balanced()<<"\n";
}
}
int main(){
    Lab l;std::cout<<"SIFTWORKS PLASMA LAB | qualitative cell-equivalent model, not real tool settings\n"
    <<"commands: run N | step | source N | bias N | spread N | etch | deposit | section | reference | save PATH | load PATH | reset | quit\n";
    status(l);std::string line;
    while(std::cout<<"> "&&std::getline(std::cin,line)){
        std::istringstream in(line);std::string cmd;in>>cmd;auto c=l.controls();
        try{
            if(cmd=="quit")break;
            if(cmd=="run"){unsigned n;if(!(in>>n)||n>1000)throw std::runtime_error("enter 0..1000 steps");for(unsigned i=0;i<n;i++)l.step();}
            else if(cmd=="step")l.step();
            else if(cmd=="etch"||cmd=="deposit"){c.operation=cmd=="etch"?Operation::Etch:Operation::Deposit;l.setControls(c);}
            else if(cmd=="source"||cmd=="bias"||cmd=="spread"){
                unsigned n;if(!(in>>n)||n>100)throw std::runtime_error("enter 0..100 normalized");
                if(cmd=="source")c.source=n;else if(cmd=="bias")c.bias=n;else c.spread=n;l.setControls(c);
            }else if(cmd=="section")section(l.section());else if(cmd=="reference")section(l.reference());
            else if(cmd=="save"||cmd=="load"){std::string p;std::getline(in>>std::ws,p);if(p.empty())throw std::runtime_error("enter path");
                if(cmd=="save"){std::ofstream f(p);l.save(f);}else{std::ifstream f(p);l=Lab::load(f);}}
            else if(cmd=="reset")l.reset();
            else if(!cmd.empty())std::cout<<"unknown command\n";
            status(l);
        }catch(const std::exception& e){std::cerr<<e.what()<<"\n";}
    }
}

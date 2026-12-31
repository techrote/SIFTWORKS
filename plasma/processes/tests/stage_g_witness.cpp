// SPDX-License-Identifier: GPL-3.0-only
#include "../beam_exchange.hpp"
#include "../../examples/beam_fixture.hpp"
#include <iostream>
#include <stdexcept>
#include <algorithm>
using namespace sift::plasma;
using namespace sift::plasma::processes;
using sift::plasma::examples::beamFacet;
int main(){
    unsigned checks=0;
    try{
        auto check=[&](bool pass,const char* name){if(!pass)throw std::runtime_error(name);++checks;};
        const auto s=beamFacet();
        const auto mask=static_cast<unsigned>(Material::Mask);
        const auto film=static_cast<unsigned>(Material::Film);
        BeamExchange normal(s,BeamMode::Removal,48), tilted(s,BeamMode::Removal,48);
        normal.advance(48,{});tilted.advance(48,{true,true,true,2});
        check(normal.ledger().removed>0,"actual etch");
        check(tilted.ledger().removed>0,"tilted actual etch");
        check(normal.section()!=tilted.section(),"different tilted occupancy");
        check(normal.section().count()[mask]==s.count()[mask],"normal mask");
        check(tilted.section().count()[mask]==s.count()[mask],"tilt mask");
        check(normal.ledger().blocked>0&&normal.ledger().escaped>0,"mask and open channel");
        check(tilted.ledger().wall>0,"wall exit");
        check(normal.section().damageAt(3,12)==0,"removed damage");
        check(normal.balanced()&&tilted.balanced(),"etch balance");
        BeamExchange capped(s,BeamMode::Removal,4);
        capped.advance(100,{false});check(capped.remaining()==4&&capped.section()==s,"source disabled");
        capped.advance(100,{});check(capped.remaining()==0&&capped.ledger().issued==4,"finite source");
        const auto stopped=capped.section();capped.advance(100,{});
        check(capped.section()==stopped&&capped.balanced(),"source exhausted");
        BeamExchange away(s,BeamMode::Removal,24);
        away.advance(24,{true,true,false,0});
        check(away.ledger().wall==24&&away.section()==s&&away.balanced(),"misorientation");
        const std::vector<unsigned> target(s.width,2);
        BeamExchange transfer(s,BeamMode::TargetTransfer,96,target);
        transfer.advance(96,{});
        check(transfer.ledger().targetReleased==48&&transfer.ledger().targetEmpty==48,"donor depletion");
        check(transfer.ledger().deposited>0,"actual film");
        check(transfer.section().count()[film]==transfer.ledger().deposited,"film census");
        check(transfer.ledger().removed==0,"no sample sputtering");
        check(transfer.section().count()[mask]==s.count()[mask],"transfer mask");
        check(transfer.section().damage==s.damage,"no damage repaint");
        check(transfer.ledger().blocked>0&&transfer.ledger().escaped>0,"transfer shadow and escape");
        check(transfer.balanced(),"transfer balance");
        BeamExchange targetOff(s,BeamMode::TargetTransfer,24,target);
        targetOff.advance(24,{true,false});
        check(targetOff.ledger().targetOff==24&&targetOff.target()==target&&targetOff.section()==s&&targetOff.balanced(),"target disabled independent source");
        BeamExchange transferAway(s,BeamMode::TargetTransfer,24,target);
        transferAway.advance(24,{true,true,false,0});
        check(transferAway.ledger().targetReleased==24&&transferAway.ledger().wall==24&&transferAway.section()==s&&transferAway.balanced(),"dep misorientation still erodes separate target");
        BeamExchange transferTilt(s,BeamMode::TargetTransfer,96,target);
        transferTilt.advance(96,{true,true,true,2});
        check(transferTilt.ledger().wall>0&&transferTilt.section()!=transfer.section()&&transferTilt.balanced(),"tilted deposition");
        auto connected=[&](const Section& result){
            for(int y=0;y<result.height;++y)for(int x=0;x<result.width;++x){
                if(result.at(x,y)!=Material::Film)continue;
                bool contact=false;
                for(auto [dx,dy]:std::vector<std::pair<int,int>>{{0,1},{0,-1},{1,0},{-1,0}})
                    if(result.inside(x+dx,y+dy) && result.at(x+dx,y+dy)!=Material::Empty
                        && result.at(x+dx,y+dy)!=Material::Mask)contact=true;
                if(!contact)return false;
            }
            return true;
        };
        check(connected(transfer.section())&&connected(transferTilt.section()),"attached film cells");
        BeamExchange sourceOff(s,BeamMode::TargetTransfer,24,target);
        sourceOff.advance(24,{false});
        check(sourceOff.target()==target&&sourceOff.section()==s&&sourceOff.ledger().issued==0&&sourceOff.balanced(),"transfer source disabled");
        check(normal.ledger().issued==48&&tilted.ledger().issued==48&&transfer.ledger().issued==96&&transferTilt.ledger().issued==96,"matched inputs");
        BeamExchange split(s,BeamMode::TargetTransfer,96,target);
        split.advance(17,{});auto copied=split;copied.advance(79,{});
        check(copied.section()==transfer.section()&&copied.ledger()==transfer.ledger()&&copied.target()==transfer.target(),"copied continuation");
        auto cover=s;for(int x=0;x<s.width;++x)cover.cells[x]=Material::Mask;
        BeamExchange blocked(cover,BeamMode::TargetTransfer,24,target);
        blocked.advance(24,{});
        check(blocked.ledger().blocked==24&&blocked.section()==cover&&blocked.balanced(),"blocked deposit");
        bool invalid=false;try{transfer.advance(1,{true,true,true,3});}catch(const std::invalid_argument&){invalid=true;}
        check(invalid&&transfer.balanced(),"invalid control");
        std::cout<<"Etch normal/tilted "<<normal.ledger().removed<<"/"<<tilted.ledger().removed
                 <<"; IBD normal/tilted "<<transfer.ledger().deposited<<"/"<<transferTilt.ledger().deposited
                 <<"; target released "<<transfer.ledger().targetReleased<<"; checks "<<checks<<"\nStage G beam exchange witness PASS\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}

// SPDX-License-Identifier: GPL-3.0-only
#include "../../examples/fresh_picture_motif.hpp"
#include "../../examples/layer_gallery.hpp"
#include "../../app/session.hpp"
#include <iostream>
#include <limits>
#include <sstream>
using namespace sift::plasma;
using namespace sift::plasma::examples;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
std::string save(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Session fresh(const Section& s){Lab l(s);std::ostringstream o;l.save(o);std::istringstream in(o.str());bool legacy=false;auto out=Session::load(in,legacy);check(legacy&&out.lab().reference()==s,"fresh canonical reference");return out;}
}
int main() try {
    using M=Material;
    const auto E=M::Empty,A=M::Mask,B=M::GaN,C=M::Film,D=M::AlGaN,F=M::InP;
    Section source{9,6,"Fictional motif card",std::vector<Material>(54,E)};
    // 3x2 asymmetric motif:
    // A B C
    // D E F
    for(int i=0;i<6;++i)source.cells[(i/3)*9+i%3]=std::array{A,B,C,D,E,F}[i];
    source.cells[3*9+5]=A; // destination obstructing colour
    auto original=source;
    const std::array<MotifTurn,4> turns{MotifTurn::None,MotifTurn::Clockwise90,MotifTurn::Half,MotifTurn::Clockwise270};
    const std::array<std::array<Material,6>,8> expected{{
      {A,B,C,D,E,F},{D,A,E,B,F,C},{F,E,D,C,B,A},{C,F,B,E,A,D},
      {C,B,A,F,E,D},{F,C,E,B,D,A},{D,E,F,A,B,C},{A,D,B,E,C,F}}};
    for(bool mirror:{false,true})for(unsigned n=0;n<4;++n){
        MotifPlacement m{{0,0,3,2},5,3,turns[n],mirror,MotifPaste::ReplaceAll};
        auto p=previewFreshMotif(source,m);check(p&&source==original,"immutable source, valid transform");
        check(p->width==(n%2?2:3)&&p->height==(n%2?3:2),"swapped footprint dimensions");
        check(p->considered==6&&p->skipped==0&&p->unchanged+p->changed==6,"exact footprint accounting");
        for(int i=0;i<6;++i)check(p->picture.at(5+i%p->width,3+i/p->width)==expected[(mirror?4:0)+n][i],"explicit asymmetric turn/reflection");
        for(int y=0;y<source.height;++y)for(int x=0;x<source.width;++x)
            if(x<5||x>=5+p->width||y<3||y>=3+p->height)check(p->picture.at(x,y)==source.at(x,y),"outside footprint untouched");
    }
    MotifPlacement overlap{{0,0,3,2},1,0,MotifTurn::None,false,MotifPaste::ReplaceAll};
    auto p=previewFreshMotif(source,overlap);check(p&&p->picture.at(1,0)==A&&p->picture.at(2,0)==B&&p->picture.at(3,0)==C,"overlap reads snapshot, not smeared");
    check(p->picture.at(1,1)==D&&p->picture.at(2,1)==E&&p->picture.at(3,1)==F,"overlap includes clear cells");
    // Transparent source leaves destination untouched; empty-only refuses overwriting an existing colour.
    auto occupied=source;occupied.cells[4*9+6]=F;
    MotifPlacement place{{0,0,3,2},5,3,MotifTurn::None,false,MotifPaste::SkipEmptySource};
    p=previewFreshMotif(occupied,place);check(p&&p->skipped==1&&p->picture.at(6,4)==F,"transparent empty source");
    place.paste=MotifPaste::EmptyDestinationOnly;
    p=previewFreshMotif(occupied,place);check(p&&p->skipped==2&&p->picture.at(5,3)==A&&p->picture.at(6,4)==F,"destination protection");
    check(!acceptFreshMotif(source,occupied,place),"stale whole source refused");
    check(acceptFreshMotif(source,source,place).has_value(),"exact acceptance");
    auto invalid=place;invalid.x=std::numeric_limits<int>::max();check(!previewFreshMotif(source,invalid),"extreme destination refused");
    invalid=place;invalid.source.width=std::numeric_limits<int>::max();check(!previewFreshMotif(source,invalid),"extreme source refused");
    invalid=place;invalid.turn=static_cast<MotifTurn>(99);check(!previewFreshMotif(source,invalid),"invalid turn");
    invalid=place;invalid.paste=static_cast<MotifPaste>(99);check(!previewFreshMotif(source,invalid),"invalid paste");
    invalid=place;invalid.x=7;invalid.turn=MotifTurn::None;check(!previewFreshMotif(source,invalid),"no clipped paste");
    auto severity=source;severity.damage.assign(source.cells.size(),0);check(!previewFreshMotif(severity,place),"severity never silently discarded");
    Section maximum{512,512,"Maximum fictional chart",std::vector<Material>(512*512,E)};
    auto max=previewFreshMotif(maximum,{{0,0,512,512},0,0,MotifTurn::Clockwise90,false,MotifPaste::ReplaceAll});
    check(max&&max->considered==512u*512u&&max->unchanged==max->considered&&max->picture==maximum,"maximum bound exact no-op");
    const auto base=layerGallery();
    const MotifPlacement card{{14,12,9,7},60,10,MotifTurn::Clockwise90,true,MotifPaste::SkipEmptySource};
    auto preview=previewFreshMotif(base,card);check(preview&&preview->changed>0,"actual gallery paste changes drawing");
    auto s=fresh(preview->picture);auto baseline=fresh(base);
    const auto saved=save(s);check(s.lab().history().empty()&&s.lab().ledger().acceptedEtch==0,"drawing does not fabricate activity");
    std::istringstream in(saved);bool legacy=true;auto reopened=Session::load(in,legacy);
    check(!legacy&&save(reopened)==saved,"canonical exact save/reopen");
    s.step();reopened.step();baseline.step();
    check(save(s)==save(reopened)&&s.lab().balanced()&&baseline.lab().balanced(),"ordinary toy action after reopen");
    check(s.lab().reference()==preview->picture&&baseline.lab().reference()==base,"independent references");
    s.reset();check(s.lab().section()==preview->picture&&s.lab().history().empty(),"reset retains authored picture");
    std::cout<<"Virtual fresh picture motif PASS "<<checks<<" checks, gallery changed "<<preview->changed<<" coordinates.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

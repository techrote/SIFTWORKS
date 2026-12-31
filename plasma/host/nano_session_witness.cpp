// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <type_traits>
using namespace sift::plasma;
using namespace sift::plasma::app;
unsigned checks=0;
void check(bool b,const char* s){++checks;if(!b)throw std::runtime_error(s);}
std::string saved(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Session reopen(const Session& s){std::istringstream i(saved(s));bool legacy=true;auto r=Session::load(i,legacy);check(!legacy&&saved(r)==saved(s),"session exact roundtrip");return r;}
static_assert(!std::is_copy_constructible_v<Session> && !std::is_copy_assignable_v<Session>);
static_assert(std::is_move_constructible_v<Session> && std::is_move_assignable_v<Session>);
int main(){try{
    Session a,b,z;check(!a.select(Mode::NanoCVD),"non-pattern specimen refused");
    a.sample(Sample::Nano);b.sample(Sample::Nano);z.sample(Sample::NanoUnseeded);
    for(auto* s:{&a,&b,&z}){s->knob(0,100);}
    check(a.mode()==Mode::NanoCVD&&a.nanoGrowth()->seeds().size()==5&&z.nanoGrowth()->seeds().empty(),"sample selection owns mode");
    b.knob(2,100);
    for(int i=0;i<6;i++){a.step();b.step();z.step();}
    for(auto* s:{&a,&b,&z})check(s->lab().balanced()&&s->lab().ledger().emittedFilm==120&&s->lab().filmRemaining()==480,"canonical finite stock");
    auto ga=a.nanoGrowth(),gb=b.nanoGrowth();auto ma=ga->metrics(),mb=gb->metrics();
    check(ga->ledger().deposited==96&&gb->ledger().deposited==96&&ga->ledger().unused==24,"equal input distinct topology");
    for(unsigned i=0;i<4;i++)check(ma[i].occupied==24&&ma[i].height==24&&ma[i].width==1&&mb[i].occupied==24&&mb[i].height==8&&mb[i].width==3,"actual seed geometry");
    check(!ma[4].occupied&&!mb[4].occupied&&z.lab().section()==z.lab().reference()&&!z.lab().ledger().acceptedFilm,"sealed and unseeded negative");
    check(a.lab().section()==ga->section()&&b.lab().section()==gb->section(),"canonical geometry exact");
    a.knob(0,0);auto before=saved(a);check(a.step().emitted==0&&saved(a)==before,"zero source no mutation");
    auto r=reopen(a);check(r.nanoGrowth()->owners()==a.nanoGrowth()->owners()&&r.nanoGrowth()->metrics()==ma,"ownership exact reload");
    a.knob(0,70);r.knob(0,70);a.knob(2,100);r.knob(2,100);
    for(int i=0;i<3;i++){a.step();r.step();}
    check(saved(a)==saved(r)&&a.nanoGrowth()->owners()==r.nanoGrowth()->owners(),"mixed shape and cursor exact continuation");
    check(a.select(Mode::ReferenceEtch),"switch after real growth");check(a.select(Mode::NanoCVD),"switch back without any source step");
    check(a.select(Mode::ReferenceEtch),"select etch after growth");a.knob(0,100);
    for(int i=0;i<12;i++)a.step();
    check(a.lab().ledger().removed[static_cast<unsigned>(Material::Film)]>0&&a.lab().balanced(),"grown film etchable");
    check(!a.select(Mode::NanoCVD),"intermixed history cannot silently regain old owners");
    auto mixed=reopen(a);check(mixed.lab().section()==a.lab().section(),"mixed canonical history reopen");
    mixed.reset();check(mixed.select(Mode::NanoCVD)&&mixed.nanoGrowth()->ledger().emitted==0,"reset restores seed geometry");
    for(int i=0;i<40;i++)b.step();
    before=saved(b);check(b.lab().filmRemaining()==0&&b.step().emitted==0&&before==saved(b),"depleted stock no mutation");
    auto br=reopen(b);check(br.nanoGrowth()->owners()==b.nanoGrowth()->owners(),"depleted roundtrip");
    Session ald;ald.sample(Sample::Coating);ald.select(Mode::ALD);ald.step();
    auto moved=std::move(ald);for(int i=0;i<3;i++)moved.step();
    check(moved.lab().surfaceCycles()==1&&moved.lab().balanced(),"move active ALD preserves identity");
    std::cout<<checks<<" Stage F canonical session checks; axial/fanned 96 film each, 120 packets, four sites, sealed/unseeded zero; exact reload and depleted control\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

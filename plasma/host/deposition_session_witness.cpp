// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using processes::SurfacePhase;
unsigned checks=0;
void check(bool b,const char* s){++checks;if(!b)throw std::runtime_error(s);}
std::string saved(const Session& s){std::ostringstream o;s.save(o);return o.str();}
std::string saved(const Lab& s){std::ostringstream o;s.save(o);return o.str();}
Session reopen(const Session& s){std::istringstream i(saved(s));bool legacy=true;auto r=Session::load(i,legacy);check(!legacy&&saved(r)==saved(s),"session exact roundtrip");return r;}
void cycle(Session& s){for(int i=0;i<4;++i)s.step();}
int main(){try{
    Session a,b;for(auto* s:{&a,&b})s->sample(Sample::Coating);
    check(a.select(Mode::PECVD)&&b.select(Mode::ICPCVD),"continuous modes selectable");
    a.knob(0,100);b.knob(0,100);
    for(int i=0;i<16;i++){a.step();b.step();}
    auto ma=examples::measureCoating(a.lab().reference(),a.lab().section());
    auto mb=examples::measureCoating(b.lab().reference(),b.lab().section());
    check(a.lab().balanced()&&b.lab().balanced()&&a.lab().ledger().emittedFilm==1920&&b.lab().ledger().emittedFilm==1920,"equal input balanced");
    check(ma.total>0&&mb.total>0&&ma.total!=mb.total&&a.lab().section()!=b.lab().section(),"different real profile");
    auto ar=reopen(a);ar.step();a.step();check(saved(ar)==saved(a),"continuous continuation");
    Session s;s.sample(Sample::Coating);check(s.select(Mode::ALD),"ALD mode");
    s.knob(0,100);auto orig=s.lab().section();s.step();
    check(s.surfacePhase()==SurfacePhase::PurgeA&&s.lab().section()==orig&&s.surfaceRemainingA()==11600,"A dose only");
    check(!s.select(Mode::PECVD),"pending phase cannot switch");
    auto r=reopen(s);s.step();r.step();check(saved(s)==saved(r)&&s.surfacePhase()==SurfacePhase::DoseB,"purge resume");
    s.step();r.step();check(s.surfacePhase()==SurfacePhase::PurgeB&&s.lab().section()==orig&&saved(s)==saved(r),"B staged");
    {
        auto bytes=saved(s); auto at=bytes.find("3 400 400\n");
        check(at!=std::string::npos,"saved pending phase record");
        bytes.replace(at,10,"2 400 400\n");
        bool rejected=false;try{std::istringstream bad(bytes);bool legacy;auto unused=Session::load(bad,legacy);}catch(const std::runtime_error&){rejected=true;}
        check(rejected,"wrong phase with B dose rejected");
    }
    auto rr=reopen(s);auto d=s.step();auto dr=rr.step();
    check(d.deposited>0&&d.deposited==dr.deposited&&s.lab().balanced()&&saved(s)==saved(rr),"atomic exact commit after reload");
    check(s.lab().surfaceCycles()==1&&s.lab().ledger().emittedFilm==400&&s.lab().surfaceRemainingA()==11600,"first cycle supplies");
    auto first=s.lab().ledger().acceptedFilm;cycle(s);
    check(s.lab().surfaceCycles()==2&&s.lab().ledger().acceptedFilm>first&&s.lab().balanced(),"two cycles produce actual film");
    check(s.select(Mode::ReferenceEtch),"switch same specimen after commit");s.step();
    check(s.lab().ledger().emittedEtch>0&&s.lab().balanced(),"film specimen remains mutable");
    auto cross=reopen(s);check(cross.lab().surfaceCycles()==2,"mixed history persisted");
    Session zero;zero.sample(Sample::Coating);zero.select(Mode::ALD);zero.knob(0,0);auto z=saved(zero);cycle(zero);check(saved(zero)==z,"zero source no cycle");
    Lab l(examples::coatingTopography());SurfaceTransaction tx(l,512,512);tx.doseEnd(400);tx.purge();tx.doseEnd(400);tx.purge();
    auto lcopy=l;auto before=saved(lcopy);try{tx.commit(lcopy);check(false,"copied lab accepted stale");}catch(const std::invalid_argument&){}
    check(saved(lcopy)==before,"copy rejection preserves bytes");
    std::istringstream importedBytes(saved(l));auto imported=Lab::load(importedBytes);before=saved(imported);
    try{tx.commit(imported);check(false,"import accepted foreign proposal");}catch(const std::invalid_argument&){}
    check(saved(imported)==before,"identical import rejection preserves bytes");
    l.reset();before=saved(l);try{tx.commit(l);check(false,"reset accepted stale");}catch(const std::invalid_argument&){}
    check(saved(l)==before,"identical reset rejection preserves bytes");
    SurfaceTransaction tx2(l,512,512);tx2.doseEnd(400);tx2.purge();tx2.doseEnd(400);tx2.purge();
    auto ctl=l.controls();ctl.source=0;l.setControls(ctl);l.step();
    before=saved(l);try{tx2.commit(l);check(false,"intervening zero step accepted stale");}catch(const std::invalid_argument&){}
    check(saved(l)==before,"zero-step rejects proposal even identical geometry");
    std::cout<<checks<<" Stage E session checks; PECVD/ICPCVD film "<<ma.total<<'/'<<mb.total<<"; ALD first "<<first<<" second cumulative "<<s.lab().ledger().acceptedFilm<<"\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}

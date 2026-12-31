// SPDX-License-Identifier: GPL-3.0-only
#include "../../examples/coating_experiment.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::examples;
using P=processes::SurfacePhase;
using H=CoatingHistory;
namespace {
unsigned checks=0;
void chk(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Session reopen(const Session& s){std::istringstream in(bytes(s));bool legacy=true;auto r=Session::load(in,legacy);chk(!legacy&&bytes(s)==bytes(r),"exact persistence");return r;}
CoatingObservation observe(const Session& s){auto before=bytes(s);auto o=observeCoating(s);chk(bool(o)&&bytes(s)==before,"read-only observation");return *o;}
void cycle(Session& s){
    auto frozen=s.lab().section();auto prev=s.lab().ledger();auto before=observe(s);
    for(auto phase:{P::PurgeA,P::DoseB,P::PurgeB}){
        s.step();auto o=observe(s);
        chk(o.pending==phase&&o.history==before.history&&o.cycles==before.cycles,"pending phase not credited as execution");
        chk(s.lab().section()==frozen&&s.lab().ledger()==prev,"no partial geometry or committed inventory");
        auto r=reopen(s);chk(observe(r).pending==phase,"pending phase restored");
    }
    s.step();auto o=observe(s);
    chk(!o.pending&&o.cycles==before.cycles+1&&o.acceptedFilm>before.acceptedFilm,"actual completed surface cycle");
    chk(s.lab().balanced()&&o.doseBIssued+o.rayIssued==s.lab().ledger().emittedFilm,"finite committed census");
}
std::uint64_t faces(const CoatingObservation& o,bool covered){std::uint64_t n=0;for(auto& r:o.regions)for(auto& m:r.interfaces)for(auto& f:m)n+=covered?f.coated:f.exposed;return n;}
}
int main(){try{
    Session s;s.sample(Sample::Coating);chk(s.select(Mode::ALD),"select cycle manually");
    chk(s.setRegions({{0,36},{36,72}}),"editable partition");
    auto o=observe(s);chk(o.history==H::None&&!o.pending&&o.selected==Mode::ALD,"selection not evidence");
    chk(s.knob(0,0),"inactive source");s.step();chk(observe(s).history==H::None&&!s.pendingSurface(),"source off no cycle");
    chk(s.knob(0,70),"toy witness source");cycle(s);cycle(s);
    auto c=observe(s);chk(c.history==H::SurfaceCycle&&c.doseAIssued>=c.doseAActivated&&c.doseAActivated>0,"surface provenance");
    chk(c.regions[0].newFilm+c.regions[1].newFilm==c.acceptedFilm,"partition counts actual grid");
    chk(c.regions[0].unreachableFilm==0&&c.regions[1].unreachableFilm==0&&faces(c,true)>0,"closed cavity negative and visible coating");
    chk(s.select(Mode::ReferenceDeposit),"manual mode change after commit");
    chk(observe(s).history==H::SurfaceCycle&&observe(s).selected==Mode::ReferenceDeposit,"selection cannot rewrite history");s.step();chk(observe(s).history==H::MixedFilm,"mixed history honest");
    auto r=reopen(s);chk(observe(r).history==H::MixedFilm,"mixed restored");
    Session ray;ray.sample(Sample::Coating);chk(ray.select(Mode::PECVD),"ray choice");
    for(int i=0;i<5;++i)ray.step();
    auto d=observe(ray);chk(d.history==H::RayFilm&&d.rayEntries>0&&!d.cycles,"ray evidence only");
    chk(ray.select(Mode::ALD)&&observe(ray).history==H::RayFilm,"selected ALD not retrospectively inferred");
    chk(d.regions[0].unreachableFilm==0,"ray sealed cavity unchanged");
    std::cout<<"Grooves committed cycle film "<<c.acceptedFilm<<", ray film "<<d.acceptedFilm<<" (unmatched issuance)\n";
    Session open;open.sample(Sample::SealedMesa);chk(open.editMaskColumn(24),"actual editable fresh mask opening");
    Session sealed;sealed.sample(Sample::SealedMesa);chk(open.select(Mode::ALD)&&sealed.select(Mode::ALD),"matched selected modes");
    cycle(open);cycle(sealed);auto a=observe(open),b=observe(sealed);
    chk(a.doseAIssued==b.doseAIssued&&a.doseBIssued==b.doseBIssued,"matched fictional committed issuance");
    chk(faces(a,false)>0&&faces(a,true)>0&&faces(b,false)==0&&faces(b,true)==0,"edited access vs sealed reference");
    chk(a.acceptedFilm>0&&b.acceptedFilm>0,"sealed mask can coat, not substrate");
    chk(reopen(open).lab().reference()==open.lab().reference(),"edited mask persists");
    std::cout<<"Edited access covered faces "<<faces(a,true)<<", sealed "<<faces(b,true)<<"\n";
    Session etched;etched.sample(Sample::Coating);chk(etched.select(Mode::ReferenceEtch),"etch negative");etched.step();chk(observe(etched).history==H::Inapplicable&&observe(etched).regions.empty(),"etch history refuses coating-only comparison");
    etched.sample(Sample::InP);chk(!observeCoating(etched),"unsupported geometry");
    std::cout<<"Virtual coating observation PASS "<<checks<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

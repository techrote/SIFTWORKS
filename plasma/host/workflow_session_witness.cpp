// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include <iostream>
#include <sstream>
using namespace sift::plasma;
using namespace sift::plasma::app;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream out;s.save(out);return out.str();}
Session reopened(const Session& s){bool legacy=true;std::istringstream in(bytes(s));auto copy=Session::load(in,legacy);check(!legacy&&bytes(copy)==bytes(s),"round trip");return copy;}
int main(){try{
    for(auto sample:{Sample::InP,Sample::Mesa,Sample::SealedMesa})for(auto coating:{Mode::PECVD,Mode::ICPCVD}){
        Session s;s.sample(sample);processes::FieldSpec f;f.family=processes::FieldFamily::DirectedSpot;f.sourceX=5;
        check(s.setField(f),"field");int w=s.lab().section().width;
        check(s.setRegions({{0,w/4},{w/4,w/2},{w/2,w}}),"regions");
        auto fresh=reopened(s);check(fresh.regions().size()==3&&!fresh.afterEtch(),"fresh v8 regions");
        for(int i=0;i<16;++i)s.step();
        check(s.captureAfterEtch()&&!s.captureAfterEtch(),"immutable checkpoint");
        auto frozen=s.afterEtch()->section();auto ledger=s.lab().ledger();auto stock=s.lab().etchRemaining();
        check(!s.step().emitted&&!s.select(Mode::ALD)&&!s.select(Mode::CapacitiveRIE),"guard");
        check(s.select(coating),"coat");check(s.knob(0,0),"zero");
        auto before=s.lab().section();s.step();check(s.lab().section()==before&&s.lab().ledger()==ledger,"source off");
        s.knob(0,70);for(int i=0;i<16;++i)s.step();
        check(s.lab().balanced()&&s.lab().etchRemaining()==stock&&s.afterEtch()->section()==frozen,"conservation");
        check(s.shiftRegionBoundary(w/4+1)&&!s.setRegions({{1,10},{9,11}}),"region edit and rejection");
        auto rows=s.workflow();std::uint64_t removed=0,newFilm=0,hidden=0;
        for(auto r:rows){for(auto n:r.removed)removed+=n;newFilm+=r.newFilm;hidden+=r.unreachableFilm;}
        check(removed==s.lab().ledger().acceptedEtch&&newFilm==s.lab().ledger().acceptedFilm&&!hidden,"regional sums");
        if(sample==Sample::SealedMesa)check(!removed,"occluded control");
        auto copy=reopened(s);for(int i=0;i<3;++i){copy.step();s.step();}
        check(bytes(copy)==bytes(s),"resume drift");
        std::cout<<"Toy matched workflow: "<<unsigned(sample)<<" / "<<unsigned(coating)<<" removed "<<removed<<" film "<<newFilm<<"\n";
        s.reset();check(!s.afterEtch()&&s.regions().empty(),"reset");
    }
    std::cout<<"Workflow session PASS\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}

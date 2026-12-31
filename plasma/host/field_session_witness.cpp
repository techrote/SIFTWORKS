// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
void check(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
int main(){try{
    Session off, legacy;check(off.setField(std::nullopt),"off");for(int i=0;i<8;i++){off.step();legacy.step();}
    check(bytes(off)==bytes(legacy),"off changes legacy");
    Session spot,plate,dark;processes::FieldSpec f;f.family=processes::FieldFamily::DirectedSpot;f.sourceX=8;
    check(spot.setField(f),"spot select");f.family=processes::FieldFamily::FlatPlate;check(plate.setField(f),"plate select");
    auto verify=[](const Session& s){std::array<std::uint64_t,3> totals{};for(auto col:s.fieldColumns())for(int d=0;d<3;d++)totals[d]+=col[d];check(totals==s.field()->directions,"projection lost weights");};
    verify(spot);verify(plate);f.sourceWeight=0;check(dark.setField(f),"dark select");auto before=bytes(dark);check(!dark.step().emitted&&bytes(dark)==before,"dark mutated");
    for(int i=0;i<24;i++){spot.step();plate.step();}
    check(spot.lab().section()!=plate.lab().section(),"field cosmetic only");
    check(spot.lab().balanced()&&plate.lab().balanced(),"unbalanced");
    check(!spot.setField(std::nullopt)&&!spot.select(Mode::ALD),"unsafe field mutation");
    bool legacyFlag=true;std::istringstream in(bytes(spot));auto restored=Session::load(in,legacyFlag);check(!legacyFlag&&bytes(spot)==bytes(restored),"roundtrip");
    for(int i=0;i<10;i++){spot.step();restored.step();}
    check(bytes(spot)==bytes(restored),"resume drift");
    for(auto m:{Mode::ReferenceEtch,Mode::CobraICP,Mode::CapacitiveRIE,Mode::CapacitivePE,Mode::ReferenceDeposit,Mode::PECVD,Mode::ICPCVD}){
        Session a,b;check(a.select(m)&&b.select(m),"supported mode");
        auto left=processes::FieldSpec{};left.family=processes::FieldFamily::DirectedSpot;left.sourceX=-9;left.sinkX=8;left.sinkWeight=90;
        auto right=left;right.sourceX=9;right.sinkX=-8;
        check(a.setField(left)&&b.setField(right),"mirrored controls");verify(a);verify(b);
        for(int i=0;i<12;++i){a.step();b.step();}
        check(a.lab().balanced()&&b.lab().balanced(),"supported mode balance");
        check(a.lab().section()!=b.lab().section(),"mirrored field has no material effect");
        std::cout<<shortName(m)<<": left/right accepted "<<a.lab().ledger().acceptedEtch+a.lab().ledger().acceptedFilm<<"/"<<b.lab().ledger().acceptedEtch+b.lab().ledger().acceptedFilm<<" / emitted "<<a.lab().ledger().emittedEtch+a.lab().ledger().emittedFilm<<"\n";
    }
    Session sealed;sealed.sample(Sample::SealedMesa);check(sealed.setField(processes::FieldSpec{}),"sealed");for(int i=0;i<8;i++)sealed.step();check(sealed.lab().balanced(),"sealed balance");
    spot.reset();check(spot.setField(std::nullopt),"reset off");check(spot.select(Mode::ALD),"restore other modes");
    std::cout<<"Stage H canonical field session PASS\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}

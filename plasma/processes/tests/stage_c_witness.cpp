// SPDX-License-Identifier: GPL-3.0-only
#include "../ppde.hpp"
#include "../../examples/sic_fixture.hpp"
#include <iostream>
#include <sstream>
#include <numeric>
#include <type_traits>
using namespace sift::plasma;
using namespace sift::plasma::processes;
using namespace sift::plasma::examples;
struct Checks {
    unsigned n=0;
    void check(bool ok,const char* label) {
        ++n; if(!ok) throw std::runtime_error(label);
    }
};
template<class S,class P> concept HasDamage = requires(S s,P p) { s.damage; p.damageBonus; };
template<class L=Lab,class S=Section,class P=SourceProfile>
void runtime(Checks& c) {
    auto f=polishedSiC();
    if constexpr(HasDamage<S,P>) {
        auto run=[&](bool selective,bool damaged,bool sealed,unsigned seed,unsigned endpoint,bool noSource=false) {
            auto fixture=polishedSiC(damaged,sealed);
            L lab(canonicalSiC<S>(damaged,sealed),seed,16000,0);
            auto law=polishLaw({noSource?0u:100u,75},selective);
            P profile=canonicalPolishProfile<P>(law);
            profile.packetsPerStep=1; // compare exact cell removal rather than time or dose
            c.check(lab.setControls(law.controls),"controls");
            for(unsigned i=0;i<16000 && lab.ledger().acceptedEtch<endpoint;++i) lab.step(profile);
            c.check(lab.balanced(),"budget and material balance");
            auto m=damageMetrics(fixture,lab.section(),lab.section().damage);
            c.check(lab.ledger().acceptedEtch==endpoint || sealed || noSource,"endpoint reached");
            if(sealed || noSource) c.check(lab.section()==lab.reference(),"negative section unchanged");
            std::stringstream snapshot; lab.save(snapshot);
            auto resumed=L::load(snapshot);
            c.check(resumed.section()==lab.section(),"damage persisted");
            auto a=lab.step(profile),b=resumed.step(profile);
            c.check(a.emitted==b.emitted && a.etched==b.etched &&
                    resumed.section()==lab.section() && resumed.ledger()==lab.ledger(),"exact continuation");
            lab.reset();c.check(lab.section()==lab.reference(),"damage reset");
            return m;
        };
        for(unsigned seed:{20u,42u,314u}) {
            auto generic=run(false,true,false,seed,300), selective=run(true,true,false,seed,300);
            c.check(generic.sicCells==selective.sicCells,"equal actual depth-equivalent removal");
            c.check(selective.severitySum<generic.severitySum,"preferential severity removal");
            std::cout<<"same 300 cells removed seed "<<seed<<": severity "<<generic.severitySum
                     <<" -> "<<selective.severitySum<<", damaged count "<<generic.damagedCells
                     <<" -> "<<selective.damagedCells<<"\n";
            c.check(run(false,false,false,seed,300)==run(true,false,false,seed,300),"undamaged identical");
        }
        run(true,true,true,42,300); run(true,true,false,42,300,true);
        std::cout<<"Canonical damage-aware comparisons executed.\n";
    } else {
        L ordinary(f.section,42,16000,0);
        auto law=polishLaw({100,75},false);
        auto p=law.transport;p.packetsPerStep=1;
        c.check(ordinary.setControls(law.controls),"ordinary controls");
        for(unsigned i=0;i<16000 && ordinary.ledger().acceptedEtch<300;++i) ordinary.step(p);
        auto remaining=f.severity;
        for(unsigned i=0;i<remaining.size();++i)
            if(ordinary.section().cells[i]==Material::Empty) remaining[i]=0;
        auto metrics=damageMetrics(f,ordinary.section(),remaining);
        c.check(ordinary.ledger().acceptedEtch==300 && ordinary.balanced(),"ordinary host same endpoint and stock");
        c.check(metrics.sicCells+300==damageMetrics(f,f.section,f.severity).sicCells,"actual geometry count");
        std::cout<<"Ordinary current-engine actual 300-cell control: remaining symbolic severity "
                 <<metrics.severitySum<<", damaged cells "<<metrics.damagedCells<<".\n"
                 <<"BLOCKED: damage-aware runtime adapter not instantiated; shared storage/serialization absent.\n";
    }
}
int main() {
    Checks c;
    auto f=polishedSiC();auto clean=polishedSiC(false);
    auto ordinary=polishLaw({80,75},false),selective=polishLaw({80,75});
    c.check(ordinary.controls==selective.controls && ordinary.transport==selective.transport,"matched source and base acceptance");
    c.check(f.section==clean.section,"same geometry damaged and clean");
    auto m=damageMetrics(f,f.section,f.severity);
    c.check(m.damagedCells>0 && m.peakDepth>0 && m.depthBins[3]>0,"subsurface heterogeneous damage");
    c.check(std::accumulate(m.depthBins.begin(),m.depthBins.end(),0u)==m.damagedCells,"depth totals");
    auto sic=static_cast<unsigned>(Material::SiC);
    for(unsigned sev=0;sev<=255;++sev) {
        const auto a=localAcceptance(selective.transport.etchYield[sic],selective.damageBonus[sic],static_cast<std::uint8_t>(sev));
        c.check(a>=18 && a<=93,"bounded acceptance");
        if(sev) c.check(a>=localAcceptance(18,75,static_cast<std::uint8_t>(sev-1)),"monotone severity preference");
    }
    c.check(localAcceptance(18,75,0)==18 && localAcceptance(18,75,255)==93 && localAcceptance(95,75,255)==100,"endpoints and clamp");
    c.check(localAcceptance(18,0,255)==18,"ordinary no damage dependence");
    for(unsigned i=0;i<material_count;++i) if(i!=sic) c.check(selective.damageBonus[i]==0,"SiC only");
    auto corrupted=f.severity;
    corrupted[0]=255;
    try {damageMetrics(f,f.section,corrupted);c.check(false,"empty damage accepted");} catch(const std::invalid_argument&) {c.check(true,"empty damage rejected");}
    corrupted=f.severity;
    auto damaged=std::find_if(corrupted.begin(),corrupted.end(),[](auto v){return v!=0;});
    *damaged=0;
    try {damageMetrics(f,f.section,corrupted);c.check(false,"retained damage removed");} catch(const std::invalid_argument&) {c.check(true,"retained damage rejected");}
    runtime(c);
    std::cout<<c.n<<" checks passed\n";
}

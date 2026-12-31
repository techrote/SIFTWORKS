// SPDX-License-Identifier: GPL-3.0-only
#include "../chamber_field.hpp"
#include <cmath>
#include <iostream>
#include <numeric>
#include <stdexcept>
using namespace sift::plasma::processes;
namespace {
void check(bool yes,const char* m){if(!yes)throw std::runtime_error(m);}
bool near(double a,double b){return std::abs(a-b)<1e-10;}
void balance(const Field& f){
    std::uint64_t src=0,sink=0,ret=0;
    std::array<std::uint64_t,3> dirs{};
    unsigned sites=0;
    for(const auto& s:f.sites){
        check(s.radiusSquared<=f.spec.radius*f.spec.radius,"off-disk sample");
        check(s.source==s.sink+s.retained,"site conservation");
        check(std::accumulate(s.directions.begin(),s.directions.end(),std::uint64_t{})==s.retained,"site angular conservation");
        src+=s.source;sink+=s.sink;ret+=s.retained;
        for(unsigned j=0;j<3;++j)dirs[j]+=s.directions[j];
    }
    for(const auto& b:f.bands){sites+=b.sites;check(b.source==b.sink+b.retained,"band conservation");}
    check(sites==f.sites.size() && src==f.source && sink==f.sink && ret==f.retained && dirs==f.directions,"aggregate conservation");
    double srcShare=0,sinkShare=0,retShare=0;
    for(const auto& p:f.sites){const auto a=featureSample(f,p.x,p.y);srcShare+=a.sourceShare;sinkShare+=a.sinkShare;retShare+=a.retainedShare;}
    check(near(srcShare,f.source?1:0)&&near(sinkShare,f.sink?1:0)&&near(retShare,f.retained?1:0),"disk normalized shares");
    double sum=0;
    for(unsigned i=0;i<3;++i)sum+=bandRelativeFlux(f,i)*f.bands[i].sites;
    check(near(sum,f.retained?static_cast<double>(sites):0),"band weighted average");
}
}
int main(){
try {
    FieldSpec s;
    for(unsigned family=0;family<4;++family){
        s.family=static_cast<FieldFamily>(family);
        const auto f=sampleField(s);balance(f);
        check(f.sites.size()==441,"disk geometry census");
        check(f.directions[0]==f.directions[2],"symmetric angular total");
        for(const auto& p:f.sites){
            const auto a=featureSample(f,p.x,p.y);
            const auto b=featureSample(f,-p.x,-p.y);
            check(near(a.relativeFlux,b.relativeFlux),"mirror flux");
            check(near(a.arrivalFractions[0],b.arrivalFractions[2]),"mirror angle");
            if(p.retained)check(near(std::accumulate(a.arrivalFractions.begin(),a.arrivalFractions.end(),0.0),1),"angle fractions");
        }
        std::cout<<"family "<<family<<" sites "<<f.sites.size()<<" radial ";
        for(unsigned i=0;i<3;++i)std::cout<<bandRelativeFlux(f,i)<<" ";
        std::cout<<"normal "<<double(f.directions[1])/f.retained<<"\n";
    }
    s.family=FieldFamily::BroadDome;
    const auto symmetric=sampleField(s);
    check(bandRelativeFlux(symmetric,0)>bandRelativeFlux(symmetric,2),"expected centre-edge contrast");
    s.sourceWeight=30;const auto half=sampleField(s);balance(half);
    check(2*half.source==symmetric.source && near(bandRelativeFlux(half,0),bandRelativeFlux(symmetric,0)),"source control retained shape"); s.sourceWeight=60;
    s.sourceX=5;const auto offset=sampleField(s);balance(offset);
    check(featureSample(offset,5,0).relativeFlux>featureSample(offset,-5,0).relativeFlux,"offset should break symmetry");
    s.sourceX=0;s.sinkX=5;s.sinkWeight=80;
    const auto exhaust=sampleField(s);balance(exhaust);
    check(exhaust.source==symmetric.source&&exhaust.retained<symmetric.retained,"sink accounting");
    check(featureSample(exhaust,5,0).sinkFraction>featureSample(exhaust,-5,0).sinkFraction,"off-centre sink");
    s.sinkWeight=0;s.sinkX=0;s.spread=0;const auto narrow=sampleField(s);
    s.spread=100;const auto broad=sampleField(s);balance(broad);
    check(double(narrow.directions[1])/narrow.retained>double(broad.directions[1])/broad.retained,"angular spread control");
    s.sourceWeight=0;const auto dark=sampleField(s);balance(dark);
    check(featureSample(dark,0,0).relativeFlux==0,"dark relative flux");
    check(featureSample(dark,0,0).arrivalFractions[1]==0,"dark angular fraction");
    bool rejected=false;try{featureSample(dark,12,12);}catch(const std::out_of_range&){rejected=true;}
    check(rejected,"off-disk query rejection");
    s.sourceX=13;rejected=false;try{sampleField(s);}catch(const std::invalid_argument&){rejected=true;}check(rejected,"invalid geometry");
    std::cout<<"Stage H toy field witness PASS\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}

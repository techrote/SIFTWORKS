// SPDX-License-Identifier: GPL-3.0-only
#include "../processes/chamber_field.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>
using namespace sift::plasma::processes;
namespace {
std::uint64_t checks=0, configurations=0, inspectedSites=0;
void require(bool pass,const char* why) { ++checks; if(!pass) throw std::runtime_error(why); }
bool near(double a,double b){return std::isfinite(a)&&std::isfinite(b)&&std::abs(a-b)<1e-9;}
using Counts=std::array<std::uint64_t,3>;
bool same(const FieldSite& a,const FieldSite& b) {
    return a.x==b.x&&a.y==b.y&&a.radiusSquared==b.radiusSquared&&a.band==b.band&&
        a.source==b.source&&a.sink==b.sink&&a.retained==b.retained&&a.directions==b.directions;
}
const FieldSite& site(const Field& f,int x,int y) {
    const auto it=std::find_if(f.sites.begin(),f.sites.end(),[&](auto const& p){return p.x==x&&p.y==y;});
    if(it==f.sites.end()) throw std::runtime_error("expected site missing");
    return *it;
}
void audit(const Field& f) {
    ++configurations;
    const int r=static_cast<int>(f.spec.radius), size=2*r+1;
    std::vector<bool> occupied(size*size);
    std::array<FieldBand,3> bands{};
    Counts aggregate{};
    std::array<double,3> angularReconstruction{};
    double fluxSum=0,srcShares=0,sinkShares=0,retShares=0;
    int prev=-1;
    for(auto const& p:f.sites) {
        ++inspectedSites;
        require(p.x>=-r&&p.x<=r&&p.y>=-r&&p.y<=r,"box bounds");
        const int index=(p.y+r)*size+p.x+r;
        require(index>prev&&!occupied[index],"row order/unique");
        occupied[index]=true;prev=index;
        require(p.radiusSquared==unsigned(p.x*p.x+p.y*p.y)&&p.radiusSquared<=unsigned(r*r),"geometry");
        // Independent radial classification using distance, not the integer expression.
        const double distance=std::sqrt(double(p.x*p.x+p.y*p.y));
        const unsigned band=distance<=double(r)/3?0:(distance<=2.*r/3?1:2);
        require(p.band==band,"radial classification");
        require(p.source>=p.sink&&p.source-p.sink==p.retained,"site balance");
        require(p.directions[0]+p.directions[1]+p.directions[2]==p.retained,"direction counts balance");
        auto& b=bands[band];++b.sites;b.source+=p.source;b.sink+=p.sink;b.retained+=p.retained;
        for(unsigned i=0;i<3;++i)aggregate[i]+=p.directions[i];
        const auto view=featureSample(f,p.x,p.y);
        require(near(view.relativeFlux, f.retained?double(p.retained)*f.sites.size()/f.retained:0),"site relative flux");
        require(near(view.sinkFraction,p.source?double(p.sink)/p.source:0),"site removed fraction");
        require(near(view.sourceShare,f.source?double(p.source)/f.source:0),"source share");
        require(near(view.sinkShare,f.sink?double(p.sink)/f.sink:0),"sink share");
        require(near(view.retainedShare,f.retained?double(p.retained)/f.retained:0),"retained share");
        fluxSum+=view.relativeFlux;srcShares+=view.sourceShare;sinkShares+=view.sinkShare;retShares+=view.retainedShare;
        for(unsigned i=0;i<3;++i) {
            require(near(view.arrivalFractions[i],p.retained?double(p.directions[i])/p.retained:0),"site directional fractions");
            angularReconstruction[i]+=view.retainedShare*view.arrivalFractions[i];
        }
        if(!p.retained) require(view.arrivalFractions==std::array<double,3>{},"dark site conditional fractions");
    }
    unsigned count=0;
    for(int y=-r;y<=r;++y) for(int x=-r;x<=r;++x) {
        const bool inside=x*x+y*y<=r*r;
        require(occupied[(y+r)*size+x+r]==inside,"complete disk coverage");
        count+=inside;
    }
    require(count==f.sites.size(),"site count");
    std::uint64_t src=0,snk=0,ret=0;
    double weightedBands=0;
    for(unsigned i=0;i<3;++i) {
        const auto& x=bands[i];const auto& y=f.bands[i];
        require(x.sites==y.sites&&x.source==y.source&&x.sink==y.sink&&x.retained==y.retained,"independent band ledger");
        src+=x.source;snk+=x.sink;ret+=x.retained;
        weightedBands+=bandRelativeFlux(f,i)*y.sites;
    }
    require(src==f.source&&snk==f.sink&&ret==f.retained&&src==snk+ret,"disk ledger");
    require(aggregate==f.directions,"disk direction counts");
    for(unsigned i=0;i<3;++i) require(near(angularReconstruction[i],ret?double(aggregate[i])/ret:0),"weighted angular reconstruction");
    require(near(fluxSum,ret?double(count):0)&&near(weightedBands,ret?double(count):0),"relative flux normalized");
    require(near(srcShares,src?1:0)&&near(sinkShares,snk?1:0)&&near(retShares,ret?1:0),"shares normalized");
}
void replay(const Field& a) {
    // Models rebuilding from the complete authored spec; does not assert application save format.
    const Field b=sampleField(a.spec);
    require(a.sites.size()==b.sites.size(),"replay size");
    require(a.source==b.source&&a.sink==b.sink&&a.retained==b.retained&&a.directions==b.directions,"replay total");
    for(std::size_t i=0;i<a.sites.size();++i)require(same(a.sites[i],b.sites[i]),"replay exact site");
}
void mirror(const Field& a) {
    auto s=a.spec;s.sourceX=-s.sourceX;s.sinkX=-s.sinkX;
    const auto b=sampleField(s);
    require(a.source==b.source&&a.sink==b.sink&&a.retained==b.retained,"reflected total");
    for(const auto& p:a.sites) {
        const auto& q=site(b,-p.x,p.y);
        require(p.source==q.source&&p.sink==q.sink&&p.retained==q.retained&&p.band==q.band,"reflected site");
        require(p.directions[0]==q.directions[2]&&p.directions[1]==q.directions[1]&&p.directions[2]==q.directions[0],"reflected directions");
    }
}
void reject(FieldSpec s) {
    bool failed=false;try{(void)sampleField(s);}catch(const std::invalid_argument&){failed=true;}
    require(failed,"invalid specification not rejected");
}
}
int main() {
try {
    // Boundary, mixed-control, dark-site, displaced source/sink and spec reconstruction.
    // These are invented educational integer drawing-grid weights, not real equipment values.
    for(unsigned r:{4u,7u,16u,32u}) for(unsigned family=0;family<4;++family) {
        FieldSpec s;s.radius=r;s.family=static_cast<FieldFamily>(family);
        s.sourceX=static_cast<int>(r)-1;s.sourceY=-1;
        s.sinkX=-static_cast<int>(r)/2;s.sinkY=1;
        s.spread=73;s.sourceWeight=97;s.sinkWeight=0;
        const auto noSink=sampleField(s);audit(noSink);
        s.sinkWeight=51;const auto mid=sampleField(s);audit(mid);
        s.sinkWeight=100;const auto max=sampleField(s);audit(max);
        require(noSink.source==mid.source&&mid.source==max.source,"sink does not change emitted tokens");
        require(noSink.retained>=mid.retained&&mid.retained>=max.retained,"monotone sink");
        for(std::size_t i=0;i<max.sites.size();++i) {
            require(noSink.sites[i].source==mid.sites[i].source&&mid.sites[i].source==max.sites[i].source,"site source invariant");
            require(noSink.sites[i].sink<=mid.sites[i].sink&&mid.sites[i].sink<=max.sites[i].sink,"site sink monotonic");
        }
        const auto& atSink=site(max,s.sinkX,s.sinkY);
        require(atSink.retained==0,"full local sink darkness");
        const auto v=featureSample(max,s.sinkX,s.sinkY);
        require(v.relativeFlux==0&&v.retainedShare==0&&v.arrivalFractions==std::array<double,3>{},"local dark readback");
        if(atSink.source)require(v.sinkFraction==1,"full local sink fraction");
        mirror(mid);replay(max);
        s.sourceWeight=0;const auto off=sampleField(s);audit(off);
        require(off.source==0&&off.sink==0&&off.retained==0&&off.directions==Counts{},"source disabled");
        s.sourceWeight=100;s.sourceX=-static_cast<int>(r);s.sourceY=0;s.sinkX=static_cast<int>(r);s.sinkY=0;s.sinkWeight=63;s.spread=0;
        const auto edge=sampleField(s);audit(edge);mirror(edge);
        require(site(edge,-static_cast<int>(r),0).source>0,"on-boundary source accepted");
        bool blocked=false;try{(void)featureSample(edge,static_cast<int>(r),static_cast<int>(r));}catch(const std::out_of_range&){blocked=true;}
        require(blocked,"diagonal outside disk query");
        blocked=false;try{(void)bandRelativeFlux(edge,3);}catch(const std::out_of_range&){blocked=true;}
        require(blocked,"invalid band query");
        // Reading a feature must not change the field itself.
        replay(edge);
        std::cout<<"radius "<<r<<" family "<<family<<" disk "<<edge.sites.size()<<" edge retained "<<edge.retained<<'\n';
    }
    FieldSpec s;s.radius=3;reject(s);s.radius=33;reject(s);s.radius=12;
    s.family=static_cast<FieldFamily>(4);reject(s);s.family=FieldFamily::BroadDome;
    s.sourceWeight=101;reject(s);s.sourceWeight=60;s.sinkWeight=101;reject(s);s.sinkWeight=0;s.spread=101;reject(s);s.spread=50;
    s.sourceX=12;s.sourceY=1;reject(s);s.sourceX=std::numeric_limits<int>::min();reject(s);
    s.sourceX=0;s.sourceY=0;s.sinkX=12;s.sinkY=12;reject(s);
    s.sinkX=std::numeric_limits<int>::max();reject(s);
    std::cout<<"Stage H QA disk coverage, diagnostics and reconstruction PASS: "<<configurations<<" configurations, "<<inspectedSites<<" audited sites, "<<checks<<" assertions\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}

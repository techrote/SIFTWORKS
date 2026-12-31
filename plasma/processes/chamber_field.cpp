// SPDX-License-Identifier: GPL-3.0-only
#include "chamber_field.hpp"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
namespace sift::plasma::processes {
namespace {
unsigned norm(int x,int y) { return static_cast<unsigned>(x*x+y*y); }
unsigned distanceWeight(unsigned d2,unsigned r2,unsigned spread) {
    // A fictional compact weight, not a physical transport equation.
    const unsigned limit=r2*(2+spread/25);
    return d2>=limit?0:(100*(limit-d2))/limit;
}
}
Field sampleField(FieldSpec s) {
    if(s.radius<4 || s.radius>32 || s.sourceWeight>100 || s.sinkWeight>100 || s.spread>100
       || static_cast<unsigned>(s.family)>3)
        throw std::invalid_argument("invalid toy field spec");
    const int r=static_cast<int>(s.radius);
    const unsigned r2=s.radius*s.radius;
    if(s.sourceX < -r || s.sourceX > r || s.sourceY < -r || s.sourceY > r ||
       s.sinkX < -r || s.sinkX > r || s.sinkY < -r || s.sinkY > r ||
       norm(s.sourceX,s.sourceY)>r2 || norm(s.sinkX,s.sinkY)>r2)
        throw std::invalid_argument("site offset outside disk");
    Field f; f.spec=s;
    for(int y=-r;y<=r;++y) for(int x=-r;x<=r;++x) {
        const auto d2=norm(x,y);
        if(d2>r2) continue;
        const auto proximity=distanceWeight(norm(x-s.sourceX,y-s.sourceY),r2,s.spread);
        unsigned shape=0,normal=0;
        switch(s.family) {
        case FieldFamily::BroadDome: shape=25+proximity; normal=65; break;
        case FieldFamily::FlatPlate: shape=80+proximity/5; normal=45; break;
        case FieldFamily::DiffuseCloud: shape=65+proximity/3; normal=15; break;
        case FieldFamily::DirectedSpot: shape=proximity*proximity/100; normal=90; break;
        }
        FieldSite p; p.x=x;p.y=y;p.radiusSquared=d2;
        // Equal-width radial bands, not equal-area bins; report means accordingly.
        p.band=9*d2<=r2?0:(9*d2<=4*r2?1:2);
        p.source=static_cast<std::uint64_t>(shape)*s.sourceWeight;
        const auto sinkProximity=distanceWeight(norm(x-s.sinkX,y-s.sinkY),r2,25);
        p.sink=p.source*s.sinkWeight*sinkProximity/10000;
        p.retained=p.source-p.sink;
        // Preserve left/right mirror symmetry exactly, including odd residuals.
        // Wider spreading replaces the normal lobe; offset sets coarse arrival sign.
        const unsigned narrow=normal*(100-s.spread/2)/100;
        const auto side=(p.retained*(100-narrow))/200;
        p.directions={side,p.retained-2*side,side};
        const int dx=x-s.sourceX;
        if(dx!=0) {
            const auto skew=side*static_cast<unsigned>(std::abs(dx))/(2*s.radius);
            if(dx>0){p.directions[0]-=skew;p.directions[2]+=skew;}
            else {p.directions[2]-=skew;p.directions[0]+=skew;}
        }
        f.source+=p.source;f.sink+=p.sink;f.retained+=p.retained;
        for(unsigned i=0;i<3;++i) f.directions[i]+=p.directions[i];
        auto& b=f.bands[p.band];++b.sites;b.source+=p.source;b.sink+=p.sink;b.retained+=p.retained;
        f.sites.push_back(p);
    }
    return f;
}
FeatureSample featureSample(const Field& f,int x,int y) {
    const auto p=std::find_if(f.sites.begin(),f.sites.end(),[&](const auto& q){return q.x==x&&q.y==y;});
    if(p==f.sites.end()) throw std::out_of_range("feature site outside sampled disk");
    FeatureSample result;
    if(f.retained) result.relativeFlux=static_cast<double>(p->retained)*static_cast<double>(f.sites.size())/static_cast<double>(f.retained);
    if(p->retained) for(unsigned i=0;i<3;++i)result.arrivalFractions[i]=static_cast<double>(p->directions[i])/static_cast<double>(p->retained);
    if(p->source)result.sinkFraction=static_cast<double>(p->sink)/static_cast<double>(p->source);
    if(f.source)result.sourceShare=static_cast<double>(p->source)/f.source;
    if(f.sink)result.sinkShare=static_cast<double>(p->sink)/f.sink;
    if(f.retained)result.retainedShare=static_cast<double>(p->retained)/f.retained;
    return result;
}
double bandRelativeFlux(const Field& f,unsigned band) {
    if(band>=f.bands.size())throw std::out_of_range("unknown radial band");
    const auto& b=f.bands[band];
    if(!b.sites || !f.retained)return 0;
    return static_cast<double>(b.retained)*static_cast<double>(f.sites.size())/(static_cast<double>(b.sites)*static_cast<double>(f.retained));
}
}

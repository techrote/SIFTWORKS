// SPDX-License-Identifier: GPL-3.0-only
// Independent picture-only topology/extent oracle. No physical process model.
#include "../picture_change_components.hpp"
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::processes;
namespace {
using M=Material;
std::uint64_t checks=0;
void check(bool ok,const char* reason){++checks;if(!ok)throw std::runtime_error(reason);}
struct Dsu {
    std::vector<std::size_t> p;
    explicit Dsu(std::size_t n):p(n){std::iota(p.begin(),p.end(),0);}
    std::size_t find(std::size_t n){while(p[n]!=n){p[n]=p[p[n]];n=p[n];}return n;}
    void join(std::size_t a,std::size_t b){p[find(a)]=find(b);}
};
Section section(int w,int h){return Section{w,h,"Fictional palette QA picture",std::vector<M>(std::size_t(w)*h,M::Empty)};}
void count(M a,M b,ChangeKindCounts& n){
    if(a==M::Empty)++n.additions;else if(b==M::Empty)++n.removals;else ++n.replacements;
}
void verify(const Section& a,const Section& b,std::vector<FeatureWindow> windows){
    auto ma=a.cells,mb=b.cells;
    const auto w=a.width,h=a.height;
    auto actual=pictureChangeComponents(a,b,windows);
    auto reverse=pictureChangeComponents(b,a,windows);
    check(actual&&reverse,"valid forward and reverse snapshot");
    check(a.cells==ma&&b.cells==mb,"non-mutating observer");
    check(actual->width==w&&actual->height==h&&actual->labels.size()==ma.size(),"exact picture size");
    Dsu d(ma.size());
    auto changed=[&](std::size_t i){return ma[i]!=mb[i];};
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        auto i=std::size_t(y)*w+x;
        if(!changed(i))continue;
        if(x+1<w&&changed(i+1))d.join(i,i+1);
        if(y+1<h&&changed(i+w))d.join(i,i+w);
    }
    // DSU equivalence classes are accumulated in row-major first-seen order.
    // This independently establishes both exact IDs and tight half-open extents.
    std::map<std::size_t,std::uint32_t> ids;
    std::vector<std::uint32_t> labels(ma.size());
    std::vector<PictureChangeComponent> expected;
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        auto i=std::size_t(y)*w+x;
        if(!changed(i))continue;
        auto [it,inserted]=ids.try_emplace(d.find(i),std::uint32_t(ids.size()+1));
        labels[i]=it->second;
        if(inserted)expected.push_back({it->second,x,y,x+1,y+1,{}});
        auto& c=expected[it->second-1];
        c.left=std::min(c.left,x);c.top=std::min(c.top,y);
        c.right=std::max(c.right,x+1);c.bottom=std::max(c.bottom,y+1);
        count(ma[i],mb[i],c.counts);
    }
    check(actual->components==expected,"exact row-major IDs, tight boxes, material-pair counts");
    check(actual->labels==labels,"exact label plane");
    check(reverse->labels==labels,"reverse snapshot retains topology");
    for(std::size_t i=0;i<expected.size();++i)
        std::swap(expected[i].counts.additions,expected[i].counts.removals);
    check(reverse->components==expected,"reverse additions/removals exchange, replacements unchanged");
    check(actual->regions.size()==windows.size()&&reverse->regions.size()==windows.size(),"region cardinality");
    for(std::size_t j=0;j<windows.size();++j){
        const auto window=windows[j];
        ChangeKindCounts n{};
        std::vector<bool> seen(expected.size()+1);
        for(int y=0;y<h;++y)for(int x=window.begin;x<window.end;++x){
            auto i=std::size_t(y)*w+x;
            if(changed(i)){seen[labels[i]]=true;count(ma[i],mb[i],n);}
        }
        std::vector<std::uint32_t> regionIds;
        for(std::size_t k=1;k<seen.size();++k)if(seen[k])regionIds.push_back(std::uint32_t(k));
        auto& r=actual->regions[j];auto& rr=reverse->regions[j];
        check(r.window.begin==window.begin&&r.window.end==window.end,"region extent retained");
        check(r.componentIds==regionIds&&rr.componentIds==regionIds,"exact sorted region identity set");
        check(r.counts==n,"exact clipped pair counts");
        std::swap(n.additions,n.removals);
        check(rr.counts==n,"reversed clipped pair counts");
    }
}
}
int main() try{
    // Explicit omitted-column bridge: three independently observed windows of
    // one continuous changed component with a nonrectangular branch.
    auto a=section(17,13),b=a;
    for(int x=0;x<17;++x)b.cells[6*17+x]=M::Film;
    for(int y=0;y<6;++y){a.cells[y*17+8]=M::Mask;b.cells[y*17+8]=M::Film;}
    verify(a,b,{{0,2},{7,9},{15,17}});
    auto cross=pictureChangeComponents(a,b,std::vector<FeatureWindow>{{0,2},{7,9},{15,17}});
    check(cross->components.size()==1&&cross->components[0].counts.total()==23,"three windows one bridged component");
    for(const auto& r:cross->regions)check(r.componentIds==std::vector<std::uint32_t>{1},"window bridge identity");
    // Mixed replacement/addition/removal patterns over different densities.
    std::mt19937 random(0x53494654u);
    constexpr M colors[]={M::Empty,M::Mask,M::Film};
    for(unsigned p=0;p<48;++p){
        int w=17+int(p%7),h=13+int(p%5);
        a=section(w,h);b=a;
        for(std::size_t i=0;i<a.cells.size();++i){
            a.cells[i]=colors[random()%3]; b.cells[i]=a.cells[i];
            if(random()%100<(p%4)*25+10)b.cells[i]=colors[random()%3];
        }
        verify(a,b,{{0,2},{w/2-1,w/2+2},{w-2,w}});
    }
    // True maximum legal geometry: maximal singleton components on a
    // checkerboard, then one component covering the entire picture.
    a=section(512,512);b=a;
    for(int y=0;y<512;++y)for(int x=0;x<512;++x)if((x+y)%2==0)b.cells[y*512+x]=M::Film;
    verify(a,b,{{0,1},{255,257},{511,512}});
    auto checker=pictureChangeComponents(a,b,std::vector<FeatureWindow>{{0,512}});
    check(checker->components.size()==131072&&checker->components.back().id==131072,"max extent isolated labels");
    std::fill(b.cells.begin(),b.cells.end(),M::Film);
    verify(a,b,{{0,1},{255,257},{511,512}});
    auto dense=pictureChangeComponents(a,b,std::vector<FeatureWindow>{{0,512}});
    check(dense->components.size()==1&&dense->components[0].counts.total()==262144,"max extent connected picture");
    a=section(1,1);b=a;b.cells[0]=M::Film;verify(a,b,{{0,1}});
    auto bad=b;bad.cells[0]=M::Count;
    check(!pictureChangeComponents(a,bad,std::vector<FeatureWindow>{{0,1}}),"invalid palette");
    bad=b;bad.specimen="Different picture";
    check(!pictureChangeComponents(a,bad,std::vector<FeatureWindow>{{0,1}}),"unmatched picture identity");
    a=section(8,2);b=a;
    check(!pictureChangeComponents(a,b,std::vector<FeatureWindow>{{0,1},{2,3},{4,5},{6,7}}),"too many windows");
    check(!pictureChangeComponents(a,b,std::vector<FeatureWindow>{{4,5},{1,2}}),"out of order windows");
    check(!pictureChangeComponents(a,b,std::vector<FeatureWindow>{{2,2}}),"zero-width window");
    std::cout<<"Independent virtual connected-picture topology PASS "<<checks<<" checks; 52 forward/reverse fixture pairs, max 512x512.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}


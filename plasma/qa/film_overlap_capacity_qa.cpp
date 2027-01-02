// SPDX-License-Identifier: GPL-3.0-only
#include "../processes/film_patch_overlap.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>

using namespace sift::plasma;
using namespace sift::plasma::processes;
namespace {
constexpr int extent=512,half=extent/2;
unsigned checks=0;
void require(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
Section picture(int kind){
    Section s{extent,extent,"Virtual colour-grid capacity",std::vector<Material>(extent*extent)};
    for(int y=0;y<extent;++y)for(int x=0;x<extent;++x){
        const bool film=kind==0?y%2==0:kind==1?x%2==0:kind==2?(x+y)%2==0:(x+y)%2==1;
        s.cells[std::size_t(y)*extent+x]=film?Material::Film:Material::Empty;
    }
    return s;
}
using Clock=std::chrono::steady_clock;
long ms(Clock::time_point t){return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-t).count();}
}
int main(){try{
    const auto h=picture(0),v=picture(1),c=picture(2),d=picture(3);
    const std::vector<FeatureWindow> gaps{{0,1},{73,200},{510,512}}, whole{{0,extent}};
    auto t=Clock::now();
    const auto r=filmPatchOverlap(h,v,gaps);
    const auto stripe_ms=ms(t);
    require(bool(r),"maximum stripe graph");
    require(r->before.size()==half&&r->after.size()==half,"stripe node counts");
    require(r->counts==FilmOverlapCounts{half*half,half*half,half*half},"stripe counts");
    require(r->links.size()==half*half,"every crossing edge");
    // Analytic index/degree oracle; no flood fill, labels or map under test.
    for(std::size_t a=0;a<half;++a){
        const FilmOverlapNode n{a+1,extent,half,half};
        require(r->before[a]==n&&r->after[a]==n,"global degree and stock");
        for(std::size_t b=0;b<half;++b)
            require(r->links[a*half+b]==FilmOverlapLink{a+1,b+1,1},"each sorted crossing");
    }
    require(r->regions.size()==gaps.size(),"region count");
    for(std::size_t i=0;i<gaps.size();++i){
        const auto w=gaps[i];
        const auto& z=r->regions[i];
        const int even=(w.end+1)/2-(w.begin+1)/2;
        const int odd=w.end-w.begin-even;
        require(z.window.begin==w.begin&&z.window.end==w.end,"region windows");
        require(z.counts==FilmOverlapCounts{std::uint64_t(half*odd),std::uint64_t(half*even),std::uint64_t(half*even)},"region counts");
        require(z.links.size()==std::size_t(half*even),"region links count; no gap bridging");
        std::size_t k=0;
        for(std::size_t a=1;a<=half;++a)
            for(int x=w.begin;x<w.end;++x)if(x%2==0)
                require(z.links[k++]==FilmOverlapLink{a,std::size_t(x/2+1),1},"global ids unchanged across gap");
    }
    t=Clock::now();
    auto same=filmPatchOverlap(c,c,whole);
    const auto checker_ms=ms(t);
    require(bool(same),"max singleton graph");
    constexpr std::size_t n=extent*half;
    require(same->before.size()==n&&same->after.size()==n&&same->links.size()==n,"max singleton nodes/links");
    require(same->counts==FilmOverlapCounts{0,n,0},"singleton identity");
    for(std::size_t k=0;k<n;++k){
        require(same->before[k]==FilmOverlapNode{k+1,1,1,1}&&same->after[k]==same->before[k],"max singleton exact nodes");
        require(same->links[k]==FilmOverlapLink{k+1,k+1,1},"max singleton exact links");
    }
    require(same->regions[0].links==same->links&&same->regions[0].counts==same->counts,"whole identity");
    t=Clock::now();
    auto none=filmPatchOverlap(c,d,whole);
    const auto disjoint_ms=ms(t);
    require(bool(none),"max singleton disjoint graph");
    require(none->counts==FilmOverlapCounts{n,0,n}&&none->links.empty(),"exact disjoint stock");
    require(none->before.size()==n&&none->after.size()==n,"disjoint node counts");
    for(std::size_t k=0;k<n;++k)
        require(none->before[k]==FilmOverlapNode{k+1,1,0,0}&&none->after[k]==none->before[k],"disjoint zero-degree nodes");
    require(none->regions[0].counts==none->counts&&none->regions[0].links.empty(),"disjoint whole");
    auto changed=h;changed.damage.resize(changed.cells.size());
    for(std::size_t i=0;i<changed.cells.size();++i)if(changed.cells[i]==Material::Film)changed.damage[i]=255;
    auto severity=filmPatchOverlap(changed,v,gaps);
    require(severity&&severity->links==r->links&&severity->before==r->before&&severity->after==r->after&&severity->counts==r->counts,"valid severity does not alter colour overlap");
    changed.damage[extent]=1; // first Empty cell, invalid alignment
    require(!filmPatchOverlap(changed,v,gaps),"invalid stored severity refuses");
    require(!filmPatchOverlap(h,v,std::vector<FeatureWindow>{{0,1},{1,2},{2,3},{3,4}}),"four window refusal");
    require(!filmPatchOverlap(h,v,std::vector<FeatureWindow>{{0,extent+1}}),"oversize window refusal");
    std::cout<<"Virtual film overlap capacity PASS "<<checks<<" checks; exact 512x512; stripe edges "<<r->links.size()<<", singleton edges "<<same->links.size()<<", disjoint edges "<<none->links.size()<<"; stripe/checker/disjoint "<<stripe_ms<<"/"<<checker_ms<<"/"<<disjoint_ms<<" ms\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}

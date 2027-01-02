// SPDX-License-Identifier: GPL-3.0-only
// Independent picture-only segmentation witness. No simulated process turns,
// physical material inference, recipe, calibration or equipment control.
#include "../processes/film_patch_view.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <set>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::processes;
namespace {
std::uint64_t checks=0,images=0,pixels=0;
void need(bool b,const char* msg){++checks;if(!b)throw std::runtime_error(msg);}
Section blank(int w,int h){return {w,h,"Fictional QA picture",std::vector<Material>(std::size_t(w)*h,Material::Empty)};}
// Independent disjoint-set oracle. Production uses seed/BFS traversal;
// the oracle visits each east/south edge exactly once. A component's root
// is always its earliest pixel, so independent row-major IDs are canonical.
struct Sets {
    std::vector<std::size_t> parent;
    explicit Sets(std::size_t n):parent(n){std::iota(parent.begin(),parent.end(),0);}
    std::size_t root(std::size_t i){while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;}
    void join(std::size_t i,std::size_t j){i=root(i);j=root(j);if(i!=j)parent[std::max(i,j)]=std::min(i,j);}
};
FilmPatchView independent(const Section& ref,const Section& p,const std::vector<FeatureWindow>& windows){
    FilmPatchView out;out.width=p.width;out.height=p.height;out.labels.resize(p.cells.size());
    Sets sets(p.cells.size());
    auto coloured=[&](std::size_t i){return p.cells[i]==Material::Film;};
    for(int y=0;y<p.height;++y)for(int x=0;x<p.width;++x){
        const auto i=std::size_t(y)*p.width+x;if(!coloured(i))continue;
        if(x+1<p.width&&coloured(i+1))sets.join(i,i+1);
        if(y+1<p.height&&coloured(i+p.width))sets.join(i,i+p.width);
    }
    std::vector<std::size_t> rootId(p.cells.size());
    for(std::size_t i=0;i<p.cells.size();++i){
        if(!coloured(i))continue;
        const auto root=sets.root(i);const int x=int(i%p.width),y=int(i/p.width);
        if(!rootId[root]){rootId[root]=out.patches.size()+1;out.patches.push_back({rootId[root],x,y,x+1,y+1});}
        auto& patch=out.patches[rootId[root]-1];out.labels[i]=patch.id;
        ++patch.cells;patch.alsoInReference+=ref.cells[i]==Material::Film;
        patch.left=std::min(patch.left,x);patch.top=std::min(patch.top,y);patch.right=std::max(patch.right,x+1);patch.bottom=std::max(patch.bottom,y+1);
    }
    for(auto w:windows){
        FilmPatchRegion row;row.window=w;std::set<std::size_t> ids;
        for(int y=0;y<p.height;++y)for(int x=w.begin;x<w.end;++x){
            const auto i=std::size_t(y)*p.width+x;if(!coloured(i))continue;
            ++row.cells;row.alsoInReference+=ref.cells[i]==Material::Film;ids.insert(out.labels[i]);
        }
        row.patchIds.assign(ids.begin(),ids.end());out.regions.push_back(row);
    }
    return out;
}
void exact(const FilmPatchView& a,const FilmPatchView& b){
    need(a.width==b.width&&a.height==b.height,"dimensions");
    need(a.labels==b.labels,"exact independent connected label plane");
    need(a.patches==b.patches,"exact component identities/bounds/counts");
    need(a.regions.size()==b.regions.size(),"window count");
    for(std::size_t i=0;i<a.regions.size();++i){
        const auto& x=a.regions[i];const auto& y=b.regions[i];
        need(x.window.begin==y.window.begin&&x.window.end==y.window.end,"window identity");
        need(x.cells==y.cells&&x.alsoInReference==y.alsoInReference,"window coordinate counts");
        need(x.patchIds==y.patchIds,"window global component IDs");
    }
    need(a.committedEntries==0&&!a.pendingSurface,"pure picture must not invent history");
}
FilmPatchView compare(const Section& ref,const Section& p,const std::vector<FeatureWindow>& w){
    auto actual=filmPatchPicture(ref,p,w);need(actual.has_value(),"valid graphic rejected");
    exact(*actual,independent(ref,p,w));++images;pixels+=p.cells.size();return std::move(*actual);
}
}
int main(){try{
    // Enumerate EVERY possible 4x4 binary colour arrangement, not a sample.
    // Alternate non-target colours and reference-colour locations. Gapped
    // windows must use global component IDs even through omitted columns.
    const std::vector<FeatureWindow> gapped{{0,1},{2,4}};
    for(unsigned bits=0;bits<65536;++bits){
        auto ref=blank(4,4),current=blank(4,4);
        const unsigned referenceBits=((bits<<5)|(bits>>11))^0x5a5aU;
        for(unsigned k=0;k<16;++k){
            current.cells[k]=(bits&(1u<<k))?Material::Film:static_cast<Material>(k%2?0:2);
            ref.cells[k]=(referenceBits&(1u<<k))?Material::Film:Material::Empty;
        }
        auto a=compare(ref,current,gapped);
        // Changing the observational reference must not change component IDs
        // or current geometry: only the coordinate-match count can change.
        if(bits%257==0){auto b=compare(current,current,gapped);need(a.labels==b.labels,"reference changed labels");
            need(a.patches.size()==b.patches.size(),"reference changed component count");
            for(std::size_t i=0;i<a.patches.size();++i){auto x=a.patches[i],y=b.patches[i];x.alsoInReference=x.cells;need(x==y,"reference altered component extent");}}
    }
    // Minimum dimensions and non-square geometry; disconnected diagonal
    // pixels, rows and columns stress index and boundary arithmetic.
    for(auto [w,h]:std::vector<std::pair<int,int>>{{1,1},{1,512},{512,1},{3,17},{17,3}}){
        auto p=blank(w,h),r=p;for(std::size_t i=0;i<p.cells.size();++i)if(i%3)p.cells[i]=Material::Film;
        compare(r,p,{{0,w}});
    }
    // Maximum legal graphic dimensions. A checkerboard is a worst-case
    // multiplicity of isolated pixel labels; a solid picture is one large
    // patch. Neither is a real specimen or a simulated process result.
    auto large=blank(512,512),all=large;
    for(int y=0;y<512;++y)for(int x=0;x<512;++x){const auto k=std::size_t(y)*512+x;
        if((x+y)%2==0)large.cells[k]=Material::Film;
        all.cells[k]=Material::Film;
    }
    const std::vector<FeatureWindow> thirds{{0,131},{181,350},{410,512}};
    auto checker=compare(all,large,thirds);need(checker.patches.size()==131072,"maximum isolated pixel count");
    auto solid=compare(large,all,thirds);need(solid.patches.size()==1&&solid.patches[0].cells==262144&&solid.patches[0].alsoInReference==131072,"maximum single patch");
    // Fail closed malformed graphic inputs and window lists. None of these is
    // an external file parser or a real-world process input.
    auto base=blank(4,4),bad=base;
    const std::vector<FeatureWindow> whole{{0,4}};
    auto refuse=[&](const Section& a,const Section& b,const std::vector<FeatureWindow>& w){need(!filmPatchPicture(a,b,w),"invalid graphic accepted");};
    bad.width=0;refuse(base,bad,whole);bad=base;bad.height=513;refuse(base,bad,whole);
    bad=base;bad.cells[0]=static_cast<Material>(255);refuse(base,bad,whole);refuse(bad,base,whole);
    bad=base;bad.damage={1};refuse(base,bad,whole);bad=base;bad.damage.resize(16,1);refuse(base,bad,whole);
    bad=base;bad.specimen="Different graphic";refuse(base,bad,whole);
    bad=blank(2,8);refuse(base,bad,whole);
    for(auto w:std::vector<std::vector<FeatureWindow>>{{},{{0,0}},{{1,0}},{{-1,2}},{{0,5}},{{0,3},{2,4}},{{2,3},{0,1}},{{0,1},{1,2},{2,3},{3,4}}})refuse(base,base,w);
    std::cout<<"Independent virtual film patch oracle PASS: "<<checks<<" assertions, "<<images<<" synthetic pictures, "<<pixels<<" picture coordinates; exhaustive 4x4 plus maximum 512x512 checker/solid.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<" at assertion "<<checks<<" after "<<images<<" pictures\n";return 1;}}

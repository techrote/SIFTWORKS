// SPDX-License-Identifier: GPL-3.0-only
#include "../picture_change_rectangles.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void chk(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
using M=Material;
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
void verify(const Section& a,const Section& b,const PictureChangeBand& band){
    const auto [lo,hi]=band.window;
    std::vector<int> overlay(a.cells.size());
    std::uint64_t area=0,changes=0;std::array<Counts,material_count> census{};
    for(std::size_t i=0;i<band.rectangles.size();++i){
        const auto& r=band.rectangles[i];
        chk(r.left>=lo&&r.left<r.right&&r.right<=hi&&r.top>=0&&r.top<r.bottom&&r.bottom<=a.height,"valid clipped rectangle");
        chk(r.before!=r.after,"only changes");
        // Each constituent row was a maximal same ordered pair run.
        for(int y=r.top;y<r.bottom;++y){
            if(r.left>lo)chk(a.at(r.left-1,y)!=r.before||b.at(r.left-1,y)!=r.after,"left maximal");
            if(r.right<hi)chk(a.at(r.right,y)!=r.before||b.at(r.right,y)!=r.after,"right maximal");
            for(int x=r.left;x<r.right;++x){
                chk(a.at(x,y)==r.before&&b.at(x,y)==r.after,"actual ordered pair");
                ++overlay[std::size_t(y)*a.width+x];
                ++area;
            }
        }
        for(std::size_t j=0;j<i;++j){const auto& t=band.rectangles[j];
            chk(!(t.left==r.left&&t.right==r.right&&t.before==r.before&&t.after==r.after&&t.bottom==r.top),"vertically merged");}
    }
    for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x){
        auto m=a.at(x,y),n=b.at(x,y);bool expected=x>=lo&&x<hi&&m!=n;
        chk(overlay[std::size_t(y)*a.width+x]==int(expected),"exact nonoverlapping overlay");
        if(expected){++changes;++census[unsigned(m)][unsigned(n)];}
    }
    chk(area==changes&&band.changed==changes&&band.pairs==census,"exact cell counts");
}
PictureChangeView witness(const Session& s){
    auto stable=bytes(s);const auto& a=s.lab().reference();const auto& b=s.lab().section();
    auto v=observePictureChanges(s,std::vector<FeatureWindow>{{0,a.width}});
    chk(v&&bytes(s)==stable,"read only");
    chk(v->committedEntries==s.lab().history().size()&&v->pendingSurface==(s.pendingSurface()!=nullptr),"actual provenance");
    verify(a,b,v->regions[0]);
    return *v;
}
}
int main() try {
    Section a{5,3,"Fictional colour picture",std::vector<M>(15,M::Mask)};
    auto b=a;for(auto i:{0,1,5,6,11})b.cells[i]=M::Film;
    b.cells[3]=M::Empty;b.cells[8]=M::Empty;
    auto whole=pictureChangeRectangles(a,b,std::vector<FeatureWindow>{{0,5}});
    chk(whole&&whole->regions[0].rectangles==std::vector<PictureChangeRect>{{0,0,2,2,M::Mask,M::Film},{3,0,4,2,M::Mask,M::Empty},{1,2,2,3,M::Mask,M::Film}},"hand counted merged rectangles");
    verify(a,b,whole->regions[0]);
    auto divided=pictureChangeRectangles(a,b,std::vector<FeatureWindow>{{0,1},{1,5}});
    chk(divided&&divided->regions[0].changed+divided->regions[1].changed==whole->regions[0].changed,"window partition");
    for(auto& band:divided->regions)verify(a,b,band);
    auto gap=pictureChangeRectangles(a,b,std::vector<FeatureWindow>{{0,1},{3,4}});
    chk(gap&&gap->regions[0].changed==2&&gap->regions[1].changed==2,"gapped windows");
    auto empty=pictureChangeRectangles(a,a,std::vector<FeatureWindow>{{0,5}});
    chk(empty&&empty->regions[0].changed==0&&empty->regions[0].rectangles.empty(),"identical snapshots");
    auto bad=b;bad.cells.pop_back();chk(!pictureChangeRectangles(a,bad,std::vector<FeatureWindow>{{0,5}}),"invalid cells");
    bad=b;bad.specimen="Unmatched";chk(!pictureChangeRectangles(a,bad,std::vector<FeatureWindow>{{0,5}}),"foreign label");
    chk(!pictureChangeRectangles(a,b,std::vector<FeatureWindow>{{0,2},{1,3}}),"overlap");
    chk(!pictureChangeRectangles(a,b,std::vector<FeatureWindow>{{-1,3}}),"negative");
    chk(!pictureChangeRectangles(a,b,std::vector<FeatureWindow>{{0,6}}),"outside");
    chk(!pictureChangeRectangles(a,b,std::vector<FeatureWindow>{}),"empty windows");
    // All 3 x 3 binary change patterns, exact coverage independent of the compressor.
    Section x{3,3,"Binary colour picture",std::vector<M>(9,M::Mask)};
    for(unsigned mask=0;mask<512;++mask){
        auto y=x;for(int i=0;i<9;++i)if(mask&(1u<<i))y.cells[i]=M::Film;
        auto o=pictureChangeRectangles(x,y,std::vector<FeatureWindow>{{0,3}});
        chk(o.has_value(),"binary view");verify(x,y,o->regions[0]);
        auto repeat=pictureChangeRectangles(x,y,std::vector<FeatureWindow>{{0,3}});
        chk(repeat->regions[0].rectangles==o->regions[0].rectangles,"deterministic");
        auto split=pictureChangeRectangles(x,y,std::vector<FeatureWindow>{{0,1},{1,3}});
        for(auto& r:split->regions)verify(x,y,r);
    }
    // The largest supported picture has a bounded worst case: a distinct
    // horizontal and vertical run per changed cell. Check without quadratic
    // rectangle comparisons and contrast with a single uniform rectangle.
    Section large{512,512,"Largest fictional picture",std::vector<M>(512*512,M::Mask)};
    auto all=large;
    for(int yy=0;yy<512;++yy)for(int xx=0;xx<512;++xx)
        all.cells[std::size_t(yy)*512+xx]=(xx+yy)%2?M::Film:M::Empty;
    auto worst=pictureChangeRectangles(large,all,std::vector<FeatureWindow>{{0,512}});
    chk(worst&&worst->regions[0].rectangles.size()==all.cells.size(),"bounded largest unmerged overlay");
    for(std::size_t i=0;i<all.cells.size();++i){
        const auto& q=worst->regions[0].rectangles[i];
        chk(q==PictureChangeRect{int(i%512),int(i/512),int(i%512)+1,int(i/512)+1,M::Mask,all.cells[i]},"largest exact row-major witness");
    }
    std::fill(all.cells.begin(),all.cells.end(),M::Film);
    auto compact=pictureChangeRectangles(large,all,std::vector<FeatureWindow>{{0,512}});
    chk(compact&&compact->regions[0].changed==512*512&&compact->regions[0].rectangles==
        std::vector<PictureChangeRect>{{0,0,512,512,M::Mask,M::Film}},"largest uniform collapse");
    Session s;s.sample(Sample::Coating);auto baseline=witness(s);
    chk(baseline.regions[0].rectangles.empty(),"fresh canonical no differences");
    chk(s.select(Mode::ALD),"canonical virtual mode");
    for(int i=0;i<3;++i){s.step();auto pending=witness(s);chk(pending.pendingSurface&&pending.regions[0].rectangles.empty(),"pending picture excluded");}
    s.step();auto committed=witness(s);auto& r=committed.regions[0];
    chk(committed.committedEntries==1&&!committed.pendingSurface&&r.changed>0&&!r.rectangles.empty(),"real committed change");
    const auto saved=bytes(s);std::istringstream in(saved);bool legacy=true;auto reopened=Session::load(in,legacy);
    chk(!legacy&&bytes(reopened)==saved&&witness(reopened).regions[0].rectangles==r.rectangles,"exact reopen");
    s.reset();chk(witness(s).regions[0].rectangles.empty(),"reset baseline");
    std::cout<<"Virtual picture change rectangles PASS "<<checks<<" checks; committed "<<r.changed<<" changed cells, "<<r.rectangles.size()<<" rectangles\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
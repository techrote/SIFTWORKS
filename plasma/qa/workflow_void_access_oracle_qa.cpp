// SPDX-License-Identifier: GPL-3.0-only
// Independent DSU oracle for fictional palette-picture access. No physical
// fabrication model, equipment controls, or calibration.
#include "processes/workflow_readout.hpp"
#include "examples/layer_gallery.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <vector>
using namespace sift::plasma;
using namespace sift::plasma::processes;
namespace {
std::uint64_t checks=0, cases=0, actualClosed=0, actualFilm=0, finalClosed=0, finalFilm=0, prepRemoved=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
struct Dsu {
    std::vector<std::size_t> parent;
    explicit Dsu(std::size_t n):parent(n){std::iota(parent.begin(),parent.end(),0);}
    std::size_t root(std::size_t i){while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;}
    void join(std::size_t a,std::size_t b){parent[root(a)]=root(b);}
};
// Unlike production's top-edge flood, independently join Empty neighbours
// and a synthetic exterior vertex. The shared exterior does not join solids.
std::vector<bool> accessible(const Section& s) {
    const auto n=s.cells.size();const auto w=std::size_t(s.width);
    Dsu d(n+1);
    for(std::size_t i=0;i<n;++i)if(s.cells[i]==Material::Empty){
        if(i<w)d.join(i,n);
        if(i%w!=w-1&&s.cells[i+1]==Material::Empty)d.join(i,i+1);
        if(i+w<n&&s.cells[i+w]==Material::Empty)d.join(i,i+w);
    }
    std::vector<bool> result(n);
    for(std::size_t i=0;i<n;++i)result[i]=s.cells[i]==Material::Empty&&d.root(i)==d.root(n);
    return result;
}
constexpr auto fields=std::array{
    &VoidAccessCensus::beforeOpen,&VoidAccessCensus::beforeEnclosed,
    &VoidAccessCensus::afterPrepOpen,&VoidAccessCensus::afterPrepEnclosed,
    &VoidAccessCensus::finalOpen,&VoidAccessCensus::finalEnclosed,
    &VoidAccessCensus::openFilled,&VoidAccessCensus::enclosedFilled,
    &VoidAccessCensus::closedByCoating,&VoidAccessCensus::openedThenClosed,
    &VoidAccessCensus::removedThenClosed};
void verify(const Section& a,const Section& b,const Section& c,std::span<const FeatureWindow> windows,bool actual=false){
    const auto x=accessible(a),y=accessible(b),z=accessible(c);
    const auto observed=measureWorkflow(a,b,c,windows);
    ++cases;check(observed.size()==windows.size(),"window count");
    for(std::size_t k=0;k<windows.size();++k){
        const auto w=windows[k];const auto& row=observed[k];VoidAccessCensus expected{};
        // Independent coordinate classification; no production partition helpers.
        for(std::size_t i=0;i<a.cells.size();++i){
            const int col=int(i%a.width);if(col<w.begin||col>=w.end)continue;
            const auto aa=a.cells[i],bb=b.cells[i],cc=c.cells[i];
            const std::array<bool,fields.size()> flags={
                x[i],aa==Material::Empty&&!x[i],y[i],bb==Material::Empty&&!y[i],
                z[i],cc==Material::Empty&&!z[i],y[i]&&cc==Material::Film,
                bb==Material::Empty&&!y[i]&&cc==Material::Film,
                y[i]&&cc==Material::Empty&&!z[i],
                aa==Material::Empty&&!x[i]&&y[i]&&cc==Material::Empty&&!z[i],
                aa!=Material::Empty&&y[i]&&cc==Material::Empty&&!z[i]};
            for(std::size_t f=0;f<fields.size();++f)expected.*fields[f]+=flags[f];
        }
        check(row.window.begin==w.begin&&row.window.end==w.end,"window identity");
        for(const auto member:fields)check(row.voidAccess.*member==expected.*member,"independent coordinate census");
        const auto& v=row.voidAccess;
        check(v.finalOpen+v.finalEnclosed==row.present[unsigned(Material::Empty)],"final Empty palette census");
        check(v.openFilled+v.enclosedFilled==row.newFilm&&v.enclosedFilled==row.unreachableFilm,"film and unreachable film consistency");
        check(v.afterPrepOpen+v.afterPrepEnclosed==
             v.beforeOpen+v.beforeEnclosed+std::accumulate(row.removed.begin(),row.removed.end(),std::uint64_t(0)),"preparation occupancy conservation");
        check(v.afterPrepOpen==v.finalOpen+v.openFilled+v.closedByCoating,"closure partition");
        if(actual){actualClosed+=v.closedByCoating;actualFilm+=row.newFilm;}
    }
}
Section picture(int w,int h){return {w,h,"Fictional palette oracle",std::vector<Material>(std::size_t(w)*h,Material::InP)};}
void put(Section& a,Section& b,Section& c,std::size_t i,unsigned state,Material solid=Material::InP){
    constexpr auto E=Material::Empty,F=Material::Film;
    switch(state){
    case 0:a.cells[i]=b.cells[i]=c.cells[i]=solid;break;
    case 1:a.cells[i]=solid;b.cells[i]=c.cells[i]=E;break;
    case 2:a.cells[i]=solid;b.cells[i]=E;c.cells[i]=F;break;
    case 3:a.cells[i]=b.cells[i]=c.cells[i]=E;break;
    case 4:a.cells[i]=b.cells[i]=E;c.cells[i]=F;break;
    default:throw std::logic_error("invalid fixture state");
    }
}
void exhaustive(int w,int h){
    auto a=picture(w,h),b=a,c=a;
    unsigned count=1;for(int i=0;i<w*h;++i)count*=5;
    const std::array<FeatureWindow,1> whole{{{0,w}}};
    for(unsigned pattern=0;pattern<count;++pattern){
        auto q=pattern;for(std::size_t i=0;i<a.cells.size();++i){put(a,b,c,i,q%5);q/=5;}
        verify(a,b,c,whole);
        // Gapped or segmented windows on each complete triptych, not cropped images.
        if(w==3){const std::array<FeatureWindow,2> gap{{{0,1},{2,3}}};verify(a,b,c,gap);}
        else if(w==2){const std::array<FeatureWindow,2> split{{{0,1},{1,2}}};verify(a,b,c,split);}
    }
}
std::uint32_t rnd=0x60315bc3u;
unsigned random(){rnd=1664525u*rnd+1013904223u;return rnd>>8;}
void randomized(){
    for(unsigned n=0;n<350;++n){
        const int w=2+int(random()%13),h=1+int(random()%11);
        auto a=picture(w,h),b=a,c=a;
        for(std::size_t i=0;i<a.cells.size();++i){
            const auto state=random()%5;const auto solid=state==0?Material(1+random()%7):Material::GaN;
            put(a,b,c,i,state,solid);
        }
        const std::array<FeatureWindow,1> whole{{{0,w}}};
        verify(a,b,c,whole);
        const std::array<FeatureWindow,1> inner{{{1,w}}};
        verify(a,b,c,inner);
        // Optional severity is retained in solids, cleared on removals.
        a.damage.assign(a.cells.size(),0);b.damage=a.damage;c.damage=a.damage;
        for(std::size_t i=0;i<a.cells.size();++i)if(a.cells[i]!=Material::Empty&&a.cells[i]!=Material::Mask){
            a.damage[i]=std::uint8_t(random()%256);
            if(a.cells[i]==b.cells[i])b.damage[i]=c.damage[i]=a.damage[i];
        }
        verify(a,b,c,whole);
    }
    auto a=picture(512,512),b=a,c=a;
    for(std::size_t i=0;i<a.cells.size();++i)put(a,b,c,i,random()%5);
    const std::array<FeatureWindow,3> gaps{{{0,8},{31,40},{500,512}}};
    verify(a,b,c,gaps);
}
void negatives(){
    const auto a=picture(6,5);auto b=a,c=a;
    const std::array<FeatureWindow,1> window{{{0,2}}};
    auto reject=[&](const Section& aa,const Section& bb,const Section& cc,std::span<const FeatureWindow> ww){
        bool refused=false;try{(void)measureWorkflow(aa,bb,cc,ww);}catch(const std::invalid_argument&){refused=true;}
        check(refused,"invalid full-picture or region input refused");
    };
    c.cells.back()=Material::Empty;reject(a,b,c,window);c=a;
    b.cells.back()=Material::Film;reject(a,b,c,window);b=a;
    c.specimen="Other picture";reject(a,b,c,window);c=a;
    c.cells.pop_back();reject(a,b,c,window);c=a;
    c.width=5;c.height=6;reject(a,b,c,window);c=a;
    const std::array<FeatureWindow,2> overlap{{{0,3},{2,4}}};
    const std::array<FeatureWindow,1> out{{{0,7}}},reverse{{{2,1}}},negative{{{-1,2}}};
    reject(a,b,c,overlap);reject(a,b,c,out);reject(a,b,c,reverse);reject(a,b,c,negative);reject(a,b,c,{});
    auto mask=a;mask.cells.back()=Material::Mask;b=mask;c=mask;
    b.cells.back()=c.cells.back()=Material::Empty;reject(mask,b,c,window);
    auto damage=a;damage.damage.assign(damage.cells.size(),1);b=damage;c=damage;c.damage.back()=0;reject(damage,b,c,window);
    c=b;c.damage.clear();reject(damage,b,c,window);
}
std::string bytes(const Lab& lab){std::ostringstream out;lab.save(out);return out.str();}
void canonical(){
    using namespace sift::plasma::examples;
    const auto ref=layerGallery(GalleryDrawing{{5,3,3,true},{7,4,4,false}});
    Lab lab(ref);
    for(unsigned i=0;i<4;++i)lab.step();const auto prep=lab.section();
    check(lab.ledger().acceptedEtch>0&&lab.balanced(),"actual ordinary virtual preparation");
    auto controls=lab.controls();controls.operation=Operation::Deposit;check(lab.setControls(controls),"ordinary virtual coating");
    const auto windows=galleryWindows();
    bool sawFilm=false;
    for(unsigned i=0;i<12;++i){
        lab.step();const auto saved=bytes(lab);
        verify(ref,prep,lab.section(),windows,true);
        std::istringstream in(saved);auto reopened=Lab::load(in);
        check(bytes(reopened)==saved&&reopened.section()==lab.section(),"exact committed model reopen");
        verify(ref,prep,reopened.section(),windows);
        check(bytes(lab)==saved&&lab.balanced(),"measurement nonmutating, ledger balanced");
        sawFilm|=lab.ledger().acceptedFilm>0;
    }
    check(sawFilm,"actual committed fictional additions");
    prepRemoved=lab.ledger().acceptedEtch;
    for(const auto& row:measureWorkflow(ref,prep,lab.section(),windows)){
        finalClosed+=row.voidAccess.closedByCoating;
        finalFilm+=row.newFilm;
    }
    check(finalFilm==lab.ledger().acceptedFilm&&finalClosed>0,"actual final positive closure and ledger count");
    // A reset retains selected ordinary controls but clears all committed work.
    lab.reset();check(lab.section()==ref&&lab.tick()==0&&!lab.ledger().acceptedFilm&&!lab.ledger().acceptedEtch&&lab.balanced(),"exact fresh model geometry");
    verify(ref,ref,lab.section(),windows);
}
}
int main() try{
    exhaustive(3,2);exhaustive(2,3);exhaustive(1,5);exhaustive(5,1);
    randomized();negatives();canonical();
    std::cout<<"Virtual workflow independent access oracle PASS: "<<cases<<" triptychs; "<<checks<<" checks; canonical cumulative film observations "<<actualFilm<<"; cumulative closure observations "<<actualClosed<<"; final unique virtual cells removed/film/closed "<<prepRemoved<<"/"<<finalFilm<<"/"<<finalClosed<<"\n";
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<" after "<<cases<<" cases / "<<checks<<" checks\n";return 1;}

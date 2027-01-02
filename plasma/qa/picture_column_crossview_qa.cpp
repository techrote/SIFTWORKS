// SPDX-License-Identifier: GPL-3.0-only
// Independent cross-view and scaling witness for fictional palette pictures.
#include "processes/picture_column_trace.hpp"
#include "processes/picture_triptych_view.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::processes;
namespace {
using Clock=std::chrono::steady_clock;
unsigned checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
double elapsed(Clock::time_point t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
struct Totals{std::uint64_t ac=0,ab=0,bc=0;Counts first{},middle{},last{};};
void plus(Counts& a,const Counts& b){for(unsigned i=0;i<a.size();++i)a[i]+=b[i];}
void add(Totals& n,const ColumnTrace& t){
    check(t.bookmarked&&t.changedAtBookmark&&t.changedSinceBookmark,"real third stage present");
    n.ac+=t.changedFromReference;n.ab+=*t.changedAtBookmark;n.bc+=*t.changedSinceBookmark;
    plus(n.first,t.reference.cells);plus(n.middle,t.bookmarked->cells);plus(n.last,t.current.cells);
}
void run(int w,int h){
    Section a{w,h,"Fictional drawing",std::vector<Material>(std::size_t(w)*h,Material::Empty)}, b=a,c=a;
    const Material palette[]{Material::Mask,Material::Film,Material::Empty,Material::GaN};
    // All five triptych classes, varied run lengths and differing columns.
    TriptychCounts expected{};
    Totals direct;
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        const auto i=std::size_t(y)*w+x;
        const unsigned p=(x/3+y/7)%4;
        const unsigned k=(x*3+y/4)%5;
        a.cells[i]=palette[p];
        b.cells[i]=palette[(p+(k==1||k==3||k==4))%4];
        c.cells[i]=palette[(p+(k==1||k==2)+2*(k==4))%4];
        ++expected[k];
        ++direct.first[unsigned(a.cells[i])];++direct.middle[unsigned(b.cells[i])];++direct.last[unsigned(c.cells[i])];
        direct.ac+=k==1||k==2||k==4;
        direct.ab+=k==1||k==3||k==4;
        direct.bc+=k==2||k==3||k==4;
    }
    const auto oldA=a,oldB=b,oldC=c;
    const auto p0=Clock::now();
    const FeatureWindow window{0,w};
    auto trip=pictureTriptych(a,b,c,std::span<const FeatureWindow>(&window,1));
    const auto tripMs=elapsed(p0);
    check(trip&&trip->total==expected&&trip->regions.size()==1&&trip->regions[0].counts==expected,"triptych independently classified");
    const auto t0=Clock::now();
    Totals sum;
    for(int x=0;x<w;++x){
        auto t=pictureColumnTrace(a,c,x,0,h,&b);
        check(t&&t->x==x&&t->begin==0&&t->end==h,"full explicit line");
        add(sum,*t);
    }
    const auto allMs=elapsed(t0);
    check(sum.ac==direct.ac&&sum.ab==direct.ab&&sum.bc==direct.bc,"trace distance agrees with five-class partition");
    check(sum.first==direct.first&&sum.middle==direct.middle&&sum.last==direct.last,"trace stage palettes agree with raw independent census");
    // Split at an interior y that can bisect a run. Test each stage's joined
    // maximal intervals, not just counts, preserving the absolute coordinates.
    for(int x:{0,w/3,w-1}){
        auto whole=pictureColumnTrace(a,c,x,0,h,&b);
        const int split=h/2+1;
        auto left=pictureColumnTrace(a,c,x,0,split,&b);
        auto right=pictureColumnTrace(a,c,x,split,h,&b);
        check(whole&&left&&right,"three selected row ranges");
        Totals parts,full;add(parts,*left);add(parts,*right);add(full,*whole);
        check(parts.ac==full.ac&&parts.ab==full.ab&&parts.bc==full.bc&&parts.first==full.first&&parts.middle==full.middle&&parts.last==full.last,"partition additive");
        auto join=[&](const ColumnTraceStage& lo,const ColumnTraceStage& hi,const ColumnTraceStage& all){
            auto runs=lo.intervals;for(auto r:hi.intervals){if(!runs.empty()&&runs.back().colour==r.colour){check(runs.back().end==r.begin,"adjacent join");runs.back().end=r.end;}else runs.push_back(r);}
            check(runs==all.intervals,"stitched maximal run geometry");
        };
        join(left->reference,right->reference,whole->reference);join(*left->bookmarked,*right->bookmarked,*whole->bookmarked);join(left->current,right->current,whole->current);
    }
    // Bad data outside chosen line must refuse before tracing even if the
    // chosen line itself is unchanged; no partial results on invalid source.
    auto bad=b;bad.cells.back()=Material::Count;
    check(!pictureColumnTrace(a,c,0,0,h,&bad),"bad palette elsewhere refused");
    bad=b;bad.damage={0};
    check(!pictureColumnTrace(a,c,0,0,h,&bad),"malformed elsewhere severity refused");
    check(a==oldA&&b==oldB&&c==oldC,"all inputs unchanged");
    // Timing is observation, not a pass/fail threshold. Warm repeated requests
    // preserve separate full validation costs; no cache introduced.
    const auto t1=Clock::now();std::uint64_t consume=0;
    for(int i=0;i<32;++i){auto t=pictureColumnTrace(a,c,i%w,0,h,&b);check(bool(t),"repeated line");consume+=t->changedFromReference;}
    const auto oneMs=elapsed(t1)/32;
    check(consume>0,"live repeat results");
    std::cout<<w<<"x"<<h<<" classes=";
    for(auto n:expected)std::cout<<n<<",";
    std::cout<<" differences="<<sum.ac<<"/"<<sum.ab<<"/"<<sum.bc
             <<" triptych_ms="<<tripMs<<" all_columns_ms="<<allMs<<" avg_single_ms="<<oneMs<<"\n";
}
}
int main()try{
    std::cout<<std::fixed<<std::setprecision(3);
    for(int n:{32,64,128,256,512})run(n,n);
    std::cout<<"Fictional column/three-picture readout consistency PASS "<<checks<<" checks\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<checks<<": "<<e.what()<<"\n";return 1;}

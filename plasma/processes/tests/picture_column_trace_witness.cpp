// SPDX-License-Identifier: GPL-3.0-only
#include "../picture_column_trace.hpp"
#include "../../examples/layer_gallery.hpp"
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <numeric>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::examples;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void check(bool b,const char* s){++checks;if(!b){std::cerr<<"FAIL: "<<s<<'\n';std::exit(1);}}
std::string bytes(const Session& s){std::ostringstream out;s.save(out);return out.str();}
void witnessStage(const ColumnTraceStage& observed,const Section& s,int x,int begin,int end){
    Counts expected{};
    for(int y=begin;y<end;++y)++expected[unsigned(s.at(x,y))];
    check(observed.cells==expected,"individual palette-cell census");
    int cursor=begin;
    std::optional<Material> previous;
    for(const auto& run:observed.intervals){
        check(run.begin==cursor&&run.end>run.begin&&run.end<=end,"ordered partition");
        check(!previous||*previous!=run.colour,"maximal interval, not duplicates");
        for(int y=run.begin;y<run.end;++y)check(s.at(x,y)==run.colour,"raw row reconstructed");
        cursor=run.end;previous=run.colour;
    }
    check(cursor==end,"complete clipping range");
    // Independent boundary count, at first row and each unequal raw predecessor.
    unsigned boundaries=1;
    for(int y=begin+1;y<end;++y)boundaries+=s.at(x,y)!=s.at(x,y-1);
    check(observed.intervals.size()==boundaries,"exact boundary counts");
}
void witness(const ColumnTrace& t,const Section& a,const Section& c,const Section* b){
    witnessStage(t.reference,a,t.x,t.begin,t.end);
    witnessStage(t.current,c,t.x,t.begin,t.end);
    std::uint64_t ac=0,ab=0,bc=0;
    for(int y=t.begin;y<t.end;++y){
        ac+=a.at(t.x,y)!=c.at(t.x,y);
        if(b){ab+=a.at(t.x,y)!=b->at(t.x,y);bc+=b->at(t.x,y)!=c.at(t.x,y);}
    }
    check(ac==t.changedFromReference,"exact differing row coordinates");
    if(b){
        check(t.bookmarked&&t.changedAtBookmark&&t.changedSinceBookmark,"real third stage present");
        witnessStage(*t.bookmarked,*b,t.x,t.begin,t.end);
        check(*t.changedAtBookmark==ab&&*t.changedSinceBookmark==bc,"exact stage pair differences");
    }else check(!t.bookmarked&&!t.changedAtBookmark&&!t.changedSinceBookmark,"absent stage stays absent");
}
}
int main(){
    // Two asymmetric columns; exhaustive short sequences over three toy colours.
    for(unsigned code=0;code<243;++code){
        Section a{2,5,"toy stripes",std::vector<Material>(10,Material::Mask)},c=a,b=a;
        const Material palette[]{Material::Empty,Material::Film,Material::GaN};
        unsigned q=code;
        for(int y=0;y<5;++y){a.cells[2*y]=palette[q%3];q/=3;}
        for(int y=0;y<5;++y){b.cells[2*y]=a.cells[2*(4-y)];c.cells[2*y]=palette[(unsigned(a.cells[2*y])+unsigned(y))%3];}
        const auto originalA=a,originalB=b,originalC=c;
        for(int x=0;x<2;++x)for(int begin=0;begin<5;++begin)for(int end=begin+1;end<=5;++end){
            auto t=pictureColumnTrace(a,c,x,begin,end,&b);
            check(bool(t),"valid bounded line");
            witness(*t,a,c,&b);
        }
        check(a==originalA&&b==originalB&&c==originalC,"input pictures unchanged");
    }
    Section a{2,5,"toy",std::vector<Material>(10,Material::Empty)},c=a;
    for(auto r: std::array<std::array<int,3>,6>{{{-1,0,5},{2,0,5},{0,-1,5},{0,0,6},{0,2,2},{0,3,2}}})
        check(!pictureColumnTrace(a,c,r[0],r[1],r[2]),"invalid selection refused");
    auto wrong=c;wrong.specimen="other";
    check(!pictureColumnTrace(a,c,0,0,5,&wrong),"unrelated bookmark refused");
    wrong=c;wrong.width=5;wrong.height=2;
    check(!pictureColumnTrace(a,wrong,0,0,2),"same count incompatible shape");
    wrong=c;wrong.cells[0]=Material::Count;
    check(!pictureColumnTrace(a,wrong,0,0,5),"invalid palette refused");
    wrong=c;wrong.damage={0};
    check(!pictureColumnTrace(a,wrong,0,0,5),"malformed severity refused");
    auto solid=c;solid.cells.assign(10,Material::GaN);
    wrong=solid;wrong.damage.assign(10,17);
    check(pictureColumnTrace(solid,solid,0,0,5)==pictureColumnTrace(solid,wrong,0,0,5),"valid severity deliberately ignored");
    // Canonical existing fictional gallery, actual committed mode steps, with
    // one capped bay intentionally separate from the open bay.
    Session s;GalleryDrawing drawing;drawing.right.open=false;
    check(s.authorGallery(drawing),"fresh authored gallery");
    auto initial=observePictureColumnTrace(s,18,9,25);
    check(initial&&!initial->bookmarked&&initial->changedFromReference==0,"fresh observation");
    for(int i=0;i<3;++i)s.step();
    check(s.lab().ledger().acceptedEtch>0&&s.captureAfterEtch(),"actual removal checkpoint");
    check(s.select(Mode::ReferenceDeposit),"choose existing virtual coating");
    for(int i=0;i<4;++i)s.step();
    check(s.lab().ledger().acceptedFilm>0&&s.lab().balanced(),"actual committed coating");
    const auto saved=bytes(s);
    std::uint64_t changed=0,pre=0,post=0,film=0;
    const auto* stage=&s.afterEtch()->section();
    for(int x=0;x<s.lab().section().width;++x){
        auto t=observePictureColumnTrace(s,x,0,s.lab().section().height);
        check(t&&t->committedEntries==s.lab().history().size()&&!t->pendingSurface,"canonical trace receipt");
        witness(*t,s.lab().reference(),s.lab().section(),stage);
        changed+=t->changedFromReference;pre+=*t->changedAtBookmark;post+=*t->changedSinceBookmark;
        film+=t->current.cells[unsigned(Material::Film)];
    }
    check(pre==s.lab().ledger().acceptedEtch&&post==s.lab().ledger().acceptedFilm,"column partition reconciles actual toy ledger");
    check(film==s.lab().section().count()[unsigned(Material::Film)],"film snapshot census reconciles");
    check(bytes(s)==saved,"observation not saved-state mutation");
    const auto cap=observePictureColumnTrace(s,54,12,24);
    check(cap&&cap->changedFromReference==0,"enclosed control below cap unchanged");
    std::istringstream in(saved);bool legacy=true;auto reopened=Session::load(in,legacy);
    check(!legacy&&bytes(reopened)==saved,"ordinary reopen exact");
    for(int x:{0,18,36,54,71})
        check(observePictureColumnTrace(s,x,0,44)==observePictureColumnTrace(reopened,x,0,44),"same trace from reopened bytes");
    std::cout<<"  gallery changed "<<changed<<" removed "<<pre<<" added "<<post<<" Film cells "<<film<<'\n';
    // Pending surface stage must not alter a committed pair or invent a bookmark.
    Session pending;
    check(pending.select(Mode::ALD),"existing qualitative surface mode");
    auto p0=observePictureColumnTrace(pending,24,0,pending.lab().section().height);
    pending.step();
    auto p1=observePictureColumnTrace(pending,24,0,pending.lab().section().height);
    check(p0&&p1&&p1->pendingSurface&&p1->committedEntries==0&&
          p0->current==p1->current&&!p1->bookmarked,"pending view stays committed");
    std::cout<<"Virtual picture column trace PASS: "<<checks<<" checks\n";
}

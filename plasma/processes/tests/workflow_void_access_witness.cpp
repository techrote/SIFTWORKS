// SPDX-License-Identifier: GPL-3.0-only
#include "app/session.hpp"
#include "processes/workflow_readout.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void check(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
void partitions(const VoidAccessCensus& c){
    check(c.afterPrepOpen==c.finalOpen+c.openFilled+c.closedByCoating,"open partition");
    check(c.afterPrepEnclosed+c.closedByCoating==c.finalEnclosed+c.enclosedFilled,"closed partition");
    check(c.closedByCoating>=c.openedThenClosed+c.removedThenClosed,"disjoint closure provenance");
}
void put(Section& s,int x,int y,Material m){s.cells[y*s.width+x]=m;}
std::string save(const Session& s){std::ostringstream o;s.save(o);return o.str();}
}
int main(){
    // Hand-checkable virtual picture: top corridor, two chambers and sealed dot.
    Section a{9,9,"Fictional access witness",std::vector<Material>(81,Material::GaN)};
    for(int x=0;x<9;++x)put(a,x,0,Material::Empty);
    put(a,2,1,Material::Empty);put(a,2,2,Material::Empty);
    put(a,2,4,Material::Empty);put(a,2,5,Material::Empty);
    for(int y=1;y<=5;++y)put(a,6,y,Material::Empty);
    put(a,4,7,Material::Empty);
    auto b=a;put(b,2,3,Material::Empty);
    auto c=b;put(c,2,1,Material::Film);put(c,6,2,Material::Film);
    // Verify exact global and regional membership against a hand census.
    const std::array<FeatureWindow,1> all{{{0,9}}};
    auto v=measureWorkflow(a,b,c,all)[0].voidAccess;
    check(v==VoidAccessCensus{16,3,19,1,10,8,2,0,7,2,1},"hand-counted full picture");
    partitions(v);
    const std::array<FeatureWindow,3> thirds{{{0,3},{3,6},{6,9}}};
    const auto rs=measureWorkflow(a,b,c,thirds);
    check(rs[0].voidAccess.closedByCoating==4&&rs[0].voidAccess.openedThenClosed==2&&rs[0].voidAccess.removedThenClosed==1,"left ancestry");
    check(rs[1].voidAccess.finalEnclosed==1&&rs[1].voidAccess.closedByCoating==0,"permanent sealed control");
    check(rs[2].voidAccess.closedByCoating==3,"right closure");
    // Exact left closure is 4 cells, right closure 3; the whole counts above
    // intentionally must agree with independent regional membership.
    for(const auto& r:rs)partitions(r.voidAccess);
    auto aa=a,bb=b,cc=c;
    for(auto* q:{&aa,&bb,&cc})put(*q,3,5,Material::Empty);
    const std::array<FeatureWindow,1> rightOfCap{{{3,4}}};
    const auto outside=measureWorkflow(aa,bb,cc,rightOfCap)[0].voidAccess;
    check(outside.beforeEnclosed==1&&outside.afterPrepOpen==2&&outside.finalEnclosed==1&&
        outside.closedByCoating==1&&outside.openedThenClosed==1,"access can cross excluded sealing column");
    partitions(outside);
    const auto none=measureWorkflow(a,b,b,all)[0].voidAccess;
    check(!none.closedByCoating&&!none.openFilled&&!none.enclosedFilled&&none.finalOpen==none.afterPrepOpen,"no coating control");
    auto bad=c;put(bad,8,8,Material::Empty);bool refused=false;
    try{(void)measureWorkflow(a,b,bad,all);}catch(const std::invalid_argument&){refused=true;}
    check(refused,"noncoating change refused");
    // Actual canonical gallery/sequence, not the synthetic edited picture.
    Session live;check(live.authorGallery(examples::GalleryDrawing{{5,3,3,true},{7,4,4,false}}),"gallery");
    check(live.authorSequence({{Mode::ReferenceEtch,41,9,12},{Mode::ReferenceDeposit,63,17,13}}),"virtual sequence");
    check(live.resumeSequence(),"resume");
    for(unsigned i=0;i<30&&live.sequenceProgress().state==SequenceState::Ready;++i)live.step();
    check(live.afterEtch()&&live.sequenceProgress().state==SequenceState::Complete,"actual sequence complete");
    const auto bytes=save(live);
    std::uint64_t actualFilm=0,actualClosure=0;
    for(const auto& row:live.workflow()){
        partitions(row.voidAccess);
        actualFilm+=row.newFilm;actualClosure+=row.voidAccess.closedByCoating;
        check(row.voidAccess.openFilled+row.voidAccess.enclosedFilled==row.newFilm,"actual film count");
    }
    check(save(live)==bytes,"measurement read only");
    std::istringstream in(bytes);bool legacy=true;auto reopened=Session::load(in,legacy);
    const auto x=live.workflow(),y=reopened.workflow();
    check(!legacy&&save(reopened)==bytes&&x.size()==y.size(),"exact reopen");
    for(std::size_t i=0;i<x.size();++i)check(x[i].voidAccess==y[i].voidAccess,"reopen topology");
    std::cout<<"Virtual workflow void access PASS: "<<checks<<" checks; canonical committed film "<<actualFilm
        <<"; retained empty cells whose access closed "<<actualClosure<<"\n";
}

// SPDX-License-Identifier: GPL-3.0-only
#include "../processes/workflow_readout.hpp"
#include "../app/session.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace sift::plasma;
using namespace sift::plasma::processes;
using namespace sift::plasma::app;
namespace {
uint64_t checks=0;
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
unsigned id(Material m){return static_cast<unsigned>(m);}
bool solid(Material m){return m!=Material::Mask&&m!=Material::Empty&&m!=Material::Film;}
std::string snapshot(const Session& s){std::ostringstream out;s.save(out);return out.str();}
Session reopen(const std::string& bytes){std::istringstream in(bytes);bool legacy=true;auto s=Session::load(in,legacy);check(!legacy,"current session read as legacy");return s;}

// Independent oracle: relaxation over ALL cells to a fixed point, not queue flood fill.
// Face incidences enumerated by unordered adjacent edges and their solid endpoint.
WorkflowReadout oracle(const Section& a,const Section& b,const Section& c,FeatureWindow w){
    WorkflowReadout out{};out.window=w;
    const int W=b.width,H=b.height,N=W*H;
    std::vector<int> reach(N);
    for(int x=0;x<W;++x)reach[x]=(b.cells[x]==Material::Empty);
    bool changed=true;
    while(changed){
        changed=false;
        for(int j=0;j<N;++j){
            if(reach[j]||b.cells[j]!=Material::Empty)continue;
            const int x=j%W,y=j/W;
            if((x>0&&reach[j-1])||(x+1<W&&reach[j+1])||(y>0&&reach[j-W])||(y+1<H&&reach[j+W])){
                reach[j]=1;changed=true;
            }
        }
    }
    std::vector<bool> cols(W);
    for(int j=0;j<N;++j){
        const int x=j%W,y=j/W;
        if(x<w.begin||x>=w.end)continue;
        ++out.present[id(c.cells[j])];
        if(a.cells[j]!=b.cells[j]){
            ++out.removed[id(a.cells[j])];
            if(solid(a.cells[j])){
                int top=0;while(!solid(a.cells[top*W+x]))++top;
                out.deepestRemovedCell=std::max(out.deepestRemovedCell,unsigned(y-top+1));
            }
        }
        if(b.cells[j]!=c.cells[j]){++out.newFilm;if(!reach[j])++out.unreachableFilm;}
        if(solid(b.cells[j]))cols[x]=true;
    }
    for(bool x:cols)out.columnsWithSubstrate+=x;
    auto edge=[&](int s,int open,unsigned dir){
        const int x=s%W;if(x<w.begin||x>=w.end||!solid(b.cells[s])||!reach[open])return;
        auto& f=out.interfaces[id(b.cells[s])][dir];++f.exposed;
        if(c.cells[open]==Material::Film)++f.coated;
    };
    for(int j=0;j<N;++j){
        if(j%W+1<W){edge(j,j+1,1);edge(j+1,j,1);}
        if(j/W+1<H){edge(j,j+W,2);edge(j+W,j,0);}
    }
    return out;
}
void compare(const Section& a,const Section& b,const Section& c,std::span<const FeatureWindow> windows){
    auto actual=measureWorkflow(a,b,c,windows);
    check(actual.size()==windows.size(),"region count mismatch");
    for(size_t i=0;i<windows.size();++i){
        auto g=oracle(a,b,c,windows[i]);auto& r=actual[i];
        check(r.window.begin==g.window.begin&&r.window.end==g.window.end,"window mismatch");
        check(r.present==g.present,"present mismatch");
        check(r.removed==g.removed,"removed mismatch");
        check(r.newFilm==g.newFilm&&r.unreachableFilm==g.unreachableFilm,"film access mismatch");
        check(r.columnsWithSubstrate==g.columnsWithSubstrate&&r.deepestRemovedCell==g.deepestRemovedCell,"column depth mismatch");
        check(r.interfaces==g.interfaces,"orthogonal interface mismatch");
    }
}
void exhaustive(){
    const std::array<FeatureWindow,2> split={FeatureWindow{0,1},FeatureWindow{1,3}};
    const std::array<FeatureWindow,1> whole={FeatureWindow{0,3}};
    const std::array<FeatureWindow,2> gap={FeatureWindow{0,1},FeatureWindow{2,3}};
    unsigned grids=0;
    for(unsigned trits=0;trits<19683;++trits){
        Section b{3,3,"Exhaustive toy grid",std::vector<Material>(9,Material::Empty)};
        auto a=b,c=b;
        unsigned k=trits;
        const std::array<Material,7> stock={Material::InP,Material::GaN,Material::AlGaN,Material::Si,Material::Mask,Material::SiC,Material::Film};
        for(int j=0;j<9;++j){
            unsigned state=k%3;k/=3;
            if(state==0){a.cells[j]=b.cells[j]=c.cells[j]=stock[(j+trits)%stock.size()];}
            else {
                if((j+trits)%4==0)a.cells[j]=Material::SiC;
                if(state==2)c.cells[j]=Material::Film;
            }
        }
        compare(a,b,c,whole);compare(a,b,c,split);compare(a,b,c,gap);++grids;
    }
    std::cout<<"Exhaustive ternary 3x3 checkpoints "<<grids<<" layouts, 5 windows each\n";
}
void session(Sample specimen){
    Session s;s.sample(specimen);check(s.select(Mode::CobraICP),"named etch not selectable");
    FieldSpec spec;spec.family=FieldFamily::DirectedSpot;spec.sourceX=-5;spec.sinkX=5;spec.sinkWeight=60;
    check(s.setField(spec),"field not selectable before work");
    auto before=s.lab().section();
    for(int i=0;i<18;++i)s.step();
    auto etched=s.lab().section();
    check(s.lab().ledger().acceptedEtch>0&&s.lab().balanced(),"no real etch/balance");
    auto saved=snapshot(s);auto restored=reopen(saved);check(snapshot(restored)==saved,"etch checkpoint persistence");
    check(!s.select(Mode::ALD)&&snapshot(s)==saved,"unsupported field+ALD must reject without mutation");
    for(auto mode:{Mode::PECVD,Mode::ICPCVD}){
        auto arm=reopen(saved);check(arm.select(mode),"field continuous deposition selectable");
        check(arm.knob(0,0),"pause source");auto inert=arm.lab().ledger();auto delta=arm.step();
        check(!delta.emitted&&arm.lab().section()==etched,"source off changed material");
        check(arm.lab().ledger()==inert,"source off changed ledger");
        check(arm.knob(0,100),"resume source");
        for(int i=0;i<8;++i)arm.step();
        check(arm.lab().ledger().acceptedFilm>0&&arm.lab().balanced(),"no actual deposited film/balance");
        int mid=before.width/2;
        const std::array<FeatureWindow,2> windows={FeatureWindow{0,mid},FeatureWindow{mid,before.width}};
        compare(before,etched,arm.lab().section(),windows);
        auto rows=measureWorkflow(before,etched,arm.lab().section(),windows);
        check(rows[0].unreachableFilm+rows[1].unreachableFilm==0,"actual unreachable film");
        auto again=reopen(snapshot(arm));check(snapshot(again)==snapshot(arm),"coated checkpoint persistence");
        check(again.fieldColumns()==arm.fieldColumns(),"restored chamber field launch columns");
        arm.step();again.step();check(snapshot(again)==snapshot(arm),"deterministic resumed chamber deposition");
        std::cout<<"Session sample "<<static_cast<unsigned>(specimen)<<" mode "<<static_cast<unsigned>(mode)
            <<" removed "<<arm.lab().ledger().acceptedEtch<<" film "<<arm.lab().ledger().acceptedFilm<<"\n";
    }
}
}
int main(){
    try{exhaustive();session(Sample::Mesa);session(Sample::InP);}
    catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
    std::cout<<"Independent workflow QA PASS "<<checks<<" checks\n";
}


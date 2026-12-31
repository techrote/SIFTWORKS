// SPDX-License-Identifier: GPL-3.0-only
#include "../app/session.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;

namespace {
std::uint64_t checks=0;
void require(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}
std::string bytes(const Session& s){std::ostringstream out;s.save(out);return out.str();}
std::string bytes(const Lab& s){std::ostringstream out;s.save(out);return out.str();}
Session load(const std::string& text,bool wantLegacy=false){
    bool legacy=!wantLegacy;std::istringstream in(text);auto s=Session::load(in,legacy);
    require(legacy==wantLegacy,"session version");return s;
}
bool rejects(const std::string& text){
    try{[[maybe_unused]] auto s=load(text);return false;}catch(const std::runtime_error&){return true;}
}
bool solid(Material m){return m!=Material::Empty&&m!=Material::Mask&&m!=Material::Film;}
unsigned bin(unsigned v){return v==0?0:v<=85?1:v<=170?2:3;}
std::uint64_t total(const Counts& c){return std::accumulate(c.begin(),c.end(),std::uint64_t{});}
std::vector<bool> reach(const Section& s){
    std::vector<bool> a(s.cells.size());
    for(int x=0;x<s.width;++x)a[x]=s.cells[x]==Material::Empty;
    for(unsigned change=1;change;){
        change=0;
        for(int j=0;j<int(a.size());++j){
            if(a[j]||s.cells[j]!=Material::Empty)continue;
            int x=j%s.width,y=j/s.width;
            if((x&&a[j-1])||(x+1<s.width&&a[j+1])||(y&&a[j-s.width])||
               (y+1<s.height&&a[j+s.width])){a[j]=true;++change;}
        }
    }
    return a;
}
SeverityCensus oracle(const Section& a,const Section& b,const Section& c,FeatureWindow w){
    SeverityCensus out;out.measured=!a.damage.empty();
    if(!out.measured)return out;
    auto access=reach(b);
    auto owns=[&](int j){int x=j%a.width;return x>=w.begin&&x<w.end;};
    for(int j=0;j<int(a.cells.size());++j){
        if(!owns(j)||!solid(a.cells[j]))continue;
        unsigned v=a.damage[j];
        if(v){++out.initialCells;out.initialSum+=v;}
        if(b.cells[j]!=a.cells[j]){
            if(v){++out.removedCells;out.removedSum+=v;}
        }else{
            ++out.retainedBins[bin(v)];
            if(v){++out.remainingCells;out.remainingSum+=v;}
        }
    }
    auto edge=[&](int j,int n,unsigned d){
        if(!owns(j)||!solid(b.cells[j])||!access[n])return;
        auto& f=out.faceBins[bin(a.damage[j])][d];
        ++f.exposed;if(c.cells[n]==Material::Film)++f.coated;
    };
    // Iterate unordered grid edges rather than the production substrate-first loop.
    for(int j=0;j<int(a.cells.size());++j){
        if(j%a.width+1<a.width){edge(j,j+1,1);edge(j+1,j,1);}
        if(j/a.width+1<a.height){edge(j,j+a.width,2);edge(j+a.width,j,0);}
    }
    return out;
}
void compare(const Section& a,const Section& b,const Section& c,std::span<const FeatureWindow> windows){
    auto rows=measureWorkflow(a,b,c,windows);
    require(rows.size()==windows.size(),"region count");
    for(size_t i=0;i<windows.size();++i){
        auto q=oracle(a,b,c,windows[i]);
        const auto& r=rows[i];
        require(q==r.severity,"independent severity/face incidence");
        require(q.initialCells==q.removedCells+q.remainingCells,"cell conservation");
        require(q.initialSum==q.removedSum+q.remainingSum,"severity conservation");
        for(unsigned d=0;d<3;++d){
            FaceCoverage s{}, t{};
            for(const auto& material:r.interfaces){s.exposed+=material[d].exposed;s.coated+=material[d].coated;}
            for(const auto& m:q.faceBins){t.exposed+=m[d].exposed;t.coated+=m[d].coated;}
            require(!q.measured||s==t,"bin-to-material face partition");
        }
    }
}
void synthetic(){
    // Small, deterministic software fixtures. Deliberately include pre-existing Film,
    // mixed substrate kinds, isolated voids and exact severity-bin edges.
    constexpr std::array<Material,7> kinds={Material::InP,Material::GaN,Material::AlGaN,
        Material::Si,Material::SiC,Material::Mask,Material::Film};
    constexpr std::array<unsigned,8> edges={0,1,85,86,170,171,254,255};
    std::uint32_t rng=2;
    auto pick=[&](unsigned n){rng=rng*1664525u+1013904223u;return (rng>>16)%n;};
    const std::array<FeatureWindow,1> whole={FeatureWindow{0,4}};
    const std::array<FeatureWindow,3> partition={FeatureWindow{0,1},FeatureWindow{1,3},FeatureWindow{3,4}};
    const std::array<FeatureWindow,2> gap={FeatureWindow{0,1},FeatureWindow{3,4}};
    for(int k=0;k<4096;++k){
        Section a{4,4,"Toy severity oracle",std::vector<Material>(16,Material::Empty),std::vector<std::uint8_t>(16)};
        auto b=a,c=a;
        for(int j=0;j<16;++j){
            unsigned state=pick(5);
            if(state!=0){
                auto mat=kinds[pick(kinds.size())];
                a.cells[j]=mat;
                if(mat!=Material::Mask)a.damage[j]=static_cast<std::uint8_t>(edges[pick(edges.size())]);
            }
            b.cells[j]=a.cells[j];b.damage[j]=a.damage[j];
            if(state==1&&a.cells[j]!=Material::Mask){b.cells[j]=Material::Empty;b.damage[j]=0;}
            c.cells[j]=b.cells[j];c.damage[j]=b.damage[j];
            if(b.cells[j]==Material::Empty&&pick(2))c.cells[j]=Material::Film;
        }
        // An absent severity plane is unavailable rather than a zero measured surface.
        if(k%16==0){a.damage.clear();b.damage.clear();c.damage.clear();}
        compare(a,b,c,whole);compare(a,b,c,partition);compare(a,b,c,gap);
    }
    std::cout<<"Independent mixed-grid severity and cross-window audit: 4096 layouts\n";
}
void narrow(unsigned width,bool sealed){
    // Deliberately finite low virtual stock, imported through existing raw Lab route.
    Section specimen{int(width),7,"Toy narrow low inventory",std::vector<Material>(width*7,Material::Empty),std::vector<std::uint8_t>(width*7)};
    for(unsigned x=0;x<width;++x){
        if(sealed)specimen.cells[1*width+x]=Material::Mask;
        for(unsigned y=3;y<7;++y){specimen.cells[y*width+x]=Material::SiC;specimen.damage[y*width+x]=static_cast<std::uint8_t>(85+(y-3)*42);}
    }
    Lab raw(specimen,12345,3,2);
    require(raw.setControls({Operation::Etch,100,100,0}),"raw setup");
    auto s=load(bytes(raw),true);
    require(!s.captureAfterEtch(),"tick zero cannot capture");
    auto d=s.step();require(d.emitted==3&&s.lab().etchRemaining()==0,"exact low etch stock");
    if(sealed)require(d.etched==0,"sealed stock remains");
    auto tick=s.lab().tick();auto ledger=s.lab().ledger();
    require(!s.step().emitted&&s.lab().tick()==tick+1&&s.lab().ledger()==ledger,"exhausted active etch advances history only");
    require(s.captureAfterEtch(),"capture narrow after-etch");
    require(s.regions().size()==1&&s.regions()[0].begin==0&&s.regions()[0].end==int(width),"narrow default region");
    auto frozen=bytes(*s.afterEtch()),before=bytes(s);
    require(!s.captureAfterEtch()&&!s.step().emitted&&!s.select(Mode::ALD)&&bytes(s)==before,"immutable checkpoint guard");
    require(!s.setRegions({{0,0}})&&!s.setRegions({{-1,int(width)}})&&!s.setRegions({{0,int(width)+1}})&&
        !s.shiftRegionBoundary(0)&&bytes(s)==before,"invalid window atomicity");
    require(s.select(Mode::ReferenceDeposit)&&s.knob(0,100)&&s.knob(1,100)&&s.knob(2,0),"virtual deposition selection");
    auto coat=s.step();require(coat.emitted==2&&s.lab().filmRemaining()==0,"exact low film stock");
    auto q=s.workflow();
    require(q[0].newFilm==coat.deposited&&total(q[0].removed)==s.lab().ledger().acceptedEtch,"real accepted inventory");
    compare(specimen,s.afterEtch()->section(),s.lab().section(),s.regions());
    if(sealed)require(q[0].severity.initialSum==q[0].severity.remainingSum&&!q[0].severity.removedCells,"sealed severity unchanged");
    require(s.lab().balanced()&&bytes(*s.afterEtch())==frozen,"frozen checkpoint and inventory");
    if(width==2)require(s.setRegions({{0,1},{1,2}}),"split narrow regions");
    auto clone=load(bytes(s));
    require(bytes(s)==bytes(clone)&&bytes(*clone.afterEtch())==frozen,"reopen exact");
    require(!s.step().emitted&&!clone.step().emitted&&bytes(s)==bytes(clone),"spent stock continuation");
    if(width==2){
        auto invalid=bytes(s);
        // In v8, the serialized region list follows the field flag. Match the
        // complete two-window line, and validate that corruption cannot load.
        const std::string list="\n2 0 1 1 2\n";
        auto pos=invalid.find(list);require(pos!=std::string::npos,"region list marker");
        invalid.replace(pos,list.size(),"\n2 0 2 1 2\n");
        require(rejects(invalid),"overlapping saved regions rejected");
    }
    std::cout<<"Width "<<width<<" sealed "<<sealed<<" etch "<<d.etched<<"/3 film "<<coat.deposited<<"/2\n";
    s.reset();
    require(!s.afterEtch()&&s.regions().empty()&&s.lab().section()==specimen&&s.lab().filmRemaining()==2&&s.lab().etchRemaining()==3,"reset restores exact stock/specimen");
}
void regionsOnly(){
    // The v8 envelope must preserve older special-mode state even when
    // workflow regions have been edited but no after-etch capture exists.
    for(auto special:{Mode::ALD,Mode::NanoCVD,Mode::BeamEtch}){
        Session s;
        if(special==Mode::ALD){s.sample(Sample::Coating);require(s.select(special),"ALD selection");}
        else if(special==Mode::NanoCVD)s.sample(Sample::Nano);
        else s.sample(Sample::Beam);
        require(s.mode()==special,"fixture mode");
        require(s.setRegions({{0,1},{2,s.lab().section().width}}),"gapped windows valid");
        s.step();require(!s.afterEtch()&&s.workflow().empty(),"regions-only not workflow");
        if(special==Mode::ALD)require(s.pendingSurface()!=nullptr,"pending cycle actually present");
        auto saved=bytes(s);require(saved.starts_with("SIFT_PLASMA_SESSION 8\n"),"v8 region envelope");
        auto c=load(saved);require(bytes(c)==saved,"region-only exact roundtrip");
        require(c.regions().size()==2&&!c.shiftRegionBoundary(1),"gapped boundary editing refused");
        for(int i=0;i<3;++i){s.step();c.step();}
        require(bytes(s)==bytes(c)&&s.lab().balanced(),"region-only special-mode continuation");
        std::cout<<"Regions-only v8 mode "<<id(special)<<" continued\n";
    }
}
}
int main(){
    try {synthetic();narrow(1,true);narrow(2,false);regionsOnly();}
    catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
    std::cout<<"Workflow boundary QA PASS "<<checks<<" checks\n";return 0;
}

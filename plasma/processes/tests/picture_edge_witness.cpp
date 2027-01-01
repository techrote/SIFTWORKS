// SPDX-License-Identifier: GPL-3.0-only
#include "../picture_edge_view.hpp"
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void chk(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
auto sum(const ColourPairCensus& c) {
    std::uint64_t n=0;for(const auto& r:c)n+=std::accumulate(r.begin(),r.end(),std::uint64_t{});return n;
}
using M=Material;using T=PictureEdgeTransition;
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
PictureEdgeView witness(const Session& s){
    const auto saved=bytes(s);const auto& ref=s.lab().reference();const int width=ref.width;
    std::vector<FeatureWindow> w{{0,width}};
    auto o=observePictureEdges(s,w);
    chk(o&&bytes(s)==saved,"observation immutable");
    chk(o->committedEntries==s.lab().history().size(),"entry count");
    chk(o->pendingSurface==(s.pendingSurface()!=nullptr),"pending phase metadata");
    auto& pair=o->regions[0].directions;
    for(unsigned dir=0;dir<2;++dir){
        const auto expected=std::uint64_t(width-(dir==0))*(ref.height-(dir==1));
        chk(sum(pair[dir].before)==expected&&sum(pair[dir].after)==expected,"all internal pairs");
        chk(std::accumulate(pair[dir].transitions.begin(),pair[dir].transitions.end(),std::uint64_t{})==expected,"all transitions");
    }
    std::vector<FeatureWindow> split{{0,width/2},{width/2,width}};
    auto p=observePictureEdges(s,split);chk(p&&p->regions.size()==2,"split view");
    for(unsigned d=0;d<2;++d){
        for(unsigned i=0;i<material_count;++i)for(unsigned j=0;j<material_count;++j){
            chk(pair[d].before[i][j]==p->regions[0].directions[d].before[i][j]+p->regions[1].directions[d].before[i][j],"before partition including seam");
            chk(pair[d].after[i][j]==p->regions[0].directions[d].after[i][j]+p->regions[1].directions[d].after[i][j],"after partition including seam");
        }
        for(unsigned k=0;k<pictureEdgeClasses;++k)
            chk(pair[d].transitions[k]==p->regions[0].directions[d].transitions[k]+p->regions[1].directions[d].transitions[k],"transition partition");
    }
    return *o;
}
}
int main() try {
    // All 5 classes are mutually exclusive and complete; reversal has the
    // expected New/Lost duality. Deliberately check all ordered palette pairs.
    for(unsigned a=0;a<material_count;++a)for(unsigned b=0;b<material_count;++b)
    for(unsigned c=0;c<material_count;++c)for(unsigned d=0;d<material_count;++d){
        const auto x=classifyPictureEdge(M(a),M(b),M(c),M(d));
        chk((x==T::SamePair)==(a==c&&b==d),"same ordered pair");
        chk((x==T::NewBoundary)==(a==b&&c!=d),"new boundary");
        chk((x==T::LostBoundary)==(a!=b&&c==d),"lost boundary");
        chk((x==T::ChangedBoundary)==(a!=b&&c!=d&&(a!=c||b!=d)),"changed boundary");
        chk((x==T::ChangedUniform)==(a==b&&c==d&&a!=c),"changed uniform");
    }
    Section a{3,2,"Fictional palette", {M::Mask,M::Mask,M::Film, M::InP,M::Mask,M::Film}};
    auto b=a;b.cells[1]=M::Film;
    auto p=pictureEdges(a,b,std::vector<FeatureWindow>{{0,3}});chk(p.has_value(),"valid toy");
    const auto &h=p->regions[0].directions[0],&v=p->regions[0].directions[1];
    chk(h.before[unsigned(M::Mask)][unsigned(M::Film)]==2,"ordered horizontal pair");
    chk(h.transitions==std::array<std::uint64_t,pictureEdgeClasses>{2,1,1,0,0},"hand counted horizontal transition");
    chk(v.transitions==std::array<std::uint64_t,pictureEdgeClasses>{2,1,0,0,0},"hand counted vertical transition");
    auto seam=pictureEdges(a,b,std::vector<FeatureWindow>{{0,1}});
    chk(seam&&sum(seam->regions[0].directions[0].before)==2,"horizontal crosses selected right boundary");
    auto last=pictureEdges(a,b,std::vector<FeatureWindow>{{2,3}});
    chk(last&&sum(last->regions[0].directions[0].before)==0&&sum(last->regions[0].directions[1].before)==1,"no invented exterior");
    Section one{1,1,"Singleton",{M::Empty}};
    auto z=pictureEdges(one,one,std::vector<FeatureWindow>{{0,1}});
    chk(z&&sum(z->regions[0].directions[0].before)==0&&sum(z->regions[0].directions[1].before)==0,"single cell has zero edges");
    auto bad=b;bad.cells.pop_back();chk(!pictureEdges(a,bad,std::vector<FeatureWindow>{{0,3}}),"malformed");
    bad=b;bad.specimen="Foreign";chk(!pictureEdges(a,bad,std::vector<FeatureWindow>{{0,3}}),"mismatched label");
    chk(!pictureEdges(a,b,std::vector<FeatureWindow>{{0,2},{1,3}}),"overlap refused");
    chk(!pictureEdges(a,b,std::vector<FeatureWindow>{{0,4}}),"outside refused");
    chk(!pictureEdges(a,b,std::vector<FeatureWindow>{}),"missing windows refused");
    Session s;s.sample(Sample::Coating);
    const auto stock=witness(s);
    chk(s.select(Mode::ALD),"select canonical activity");
    for(int i=0;i<3;++i){s.step();const auto pending=witness(s);
        chk(pending.pendingSurface&&pending.regions[0].directions==stock.regions[0].directions,"uncommitted picture unchanged");}
    s.step();auto committed=witness(s);
    chk(!committed.pendingSurface&&committed.committedEntries==1,"committed one entry");
    chk(committed.regions[0].directions!=stock.regions[0].directions,"actual canonical change");
    const auto saved=bytes(s);std::istringstream input(saved);bool legacy=true;auto reopened=Session::load(input,legacy);
    chk(!legacy&&saved==bytes(reopened),"exact reopen");
    chk(witness(reopened).regions[0].directions==committed.regions[0].directions,"reopened observation exact");
    s.reset();chk(witness(s).regions[0].directions==stock.regions[0].directions,"reset observation exact");
    std::cout<<"Virtual picture edge census PASS "<<checks<<" checks; committed horizontal new "
       <<committed.regions[0].directions[0].transitions[unsigned(T::NewBoundary)]
       <<", lost "<<committed.regions[0].directions[0].transitions[unsigned(T::LostBoundary)]<<'\n';
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

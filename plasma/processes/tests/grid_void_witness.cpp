// SPDX-License-Identifier: GPL-3.0-only
#include "../grid_void_view.hpp"
#include <iostream>
#include <numeric>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void chk(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
Section shape(std::initializer_list<std::string> rows){
    Section s{int(rows.begin()->size()),int(rows.size()),"Fictional grid proof",{}};
    for(auto& r:rows){chk(int(r.size())==s.width,"rectangular fixture");
        for(auto c:r)s.cells.push_back(c=='.'?Material::Empty:Material::Mask);}
    return s;
}
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Session reopen(const Session& s){auto b=bytes(s);std::istringstream in(b);bool legacy=true;auto r=Session::load(in,legacy);chk(!legacy&&bytes(r)==b,"exact reopen");return r;}
std::uint64_t empty(const Section& s){return s.count()[unsigned(Material::Empty)];}
GridVoidView witness(const Session& s,const std::vector<FeatureWindow>& w){
    const auto b=bytes(s);auto out=observeGridVoid(s,w);
    chk(out.has_value()&&bytes(s)==b,"read only");
    chk(out->committedEntries==s.lab().history().size(),"committed metadata");
    chk(out->pendingSurface==(s.pendingSurface()!=nullptr),"pending metadata");
    for(unsigned i=0;i<2;++i){const auto& g=i?out->current:out->reference;
        const auto& section=i?s.lab().section():s.lab().reference();
        chk(g.cells[1]+g.cells[2]==empty(section),"canonical empty count");
        chk(std::accumulate(g.cells.begin(),g.cells.end(),std::uint64_t{})==section.cells.size(),"complete global census");
    }
    for(std::size_t k=0;k<w.size();++k){
        const auto& r=out->regions[k];
        chk(r.window.begin==w[k].begin&&r.window.end==w[k].end,"window identity");
        auto n=std::uint64_t{};for(auto& row:r.transitions)n+=std::accumulate(row.begin(),row.end(),std::uint64_t{});
        chk(n==std::uint64_t(w[k].end-w[k].begin)*s.lab().section().height,"complete local census");
        std::uint64_t a=0,c=0;for(int y=0;y<s.lab().section().height;++y)for(int x=w[k].begin;x<w[k].end;++x){
            a+=s.lab().reference().at(x,y)==Material::Empty;c+=s.lab().section().at(x,y)==Material::Empty;
        }
        chk(a==std::accumulate(r.transitions[1].begin(),r.transitions[1].end(),std::uint64_t{})+
              std::accumulate(r.transitions[2].begin(),r.transitions[2].end(),std::uint64_t{}),"reference local empty");
        chk(c==r.transitions[0][1]+r.transitions[1][1]+r.transitions[2][1]+
              r.transitions[0][2]+r.transitions[1][2]+r.transitions[2][2],"current local empty");
    }
    return *out;
}
}
int main(){try{
    // A hand-authored toy labyrinth. The narrow opening lies OUTSIDE the
    // observed columns; clipping the classification to the window is wrong.
    auto a=shape({"#..###","##.###","##...#","######","#..##." ,"######"});
    auto b=a;b.cells[1*a.width+2]=Material::Mask;
    // Closing this single coordinate disconnects three existing empty cells in
    // the lower path. Diagonal contact and side/bottom edges are not exits.
    const std::vector<FeatureWindow> w{{3,6}};
    auto r=gridVoidChanges(a,b,w);chk(r.has_value(),"valid toy");
    chk(r->reference.openComponents==1&&r->reference.enclosedComponents==2,"reference components");
    chk(r->reference.cells==GridCensus{27,6,3},"reference global counts");
    chk(r->current.openComponents==1&&r->current.enclosedComponents==3,"isolated new pocket");
    chk(r->current.cells==GridCensus{28,2,6}&&r->current.largestEnclosed==3,"current global counts");
    chk(r->regions[0].transitions[1][2]==2,"remote opening loss affects selected window");
    chk(r->regions[0].transitions[0][0]==15&&r->regions[0].transitions[2][2]==1,"window unaffected classes");
    auto reverse=gridVoidChanges(b,a,w);chk(reverse.has_value(),"reverse view");
    for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)
        chk(r->regions[0].transitions[i][j]==reverse->regions[0].transitions[j][i],"transpose");
    auto diag=shape({".##","###","#.#"});
    auto d=gridVoidChanges(diag,diag,std::vector<FeatureWindow>{{0,3}});
    chk(d&&d->current.cells==GridCensus{7,1,1}&&d->current.enclosedComponents==1,"bottom-only pocket");
    auto corner=shape({".#","#."});
    auto h=gridVoidChanges(corner,corner,std::vector<FeatureWindow>{{0,2}});
    chk(h&&h->current.openComponents==1&&h->current.enclosedComponents==1,"diagonal not connected");
    auto full=shape({"##","##"});auto f=gridVoidChanges(full,full,std::vector<FeatureWindow>{{0,2}});
    chk(f&&f->current.cells==GridCensus{4,0,0}&&f->current.largestEnclosed==0,"no void");
    auto air=shape({"..",".."});auto e=gridVoidChanges(air,air,std::vector<FeatureWindow>{{0,2}});
    chk(e&&e->current.cells==GridCensus{0,4,0}&&e->current.openComponents==1&&e->current.enclosedComponents==0,"all open");
    chk(!gridVoidChanges(a,b,std::vector<FeatureWindow>{{0,4},{3,6}}),"overlap rejected");
    chk(!gridVoidChanges(a,b,std::vector<FeatureWindow>{{-1,3}}),"negative bounds");
    chk(!gridVoidChanges(a,b,std::vector<FeatureWindow>{{0,7}}),"overflow rejected");
    chk(!gridVoidChanges(a,b,std::vector<FeatureWindow>{}),"empty windows rejected");
    auto foreign=b;foreign.specimen="Unrelated toy";chk(!gridVoidChanges(a,foreign,w),"wrong label rejected");
    auto invalid=b;invalid.cells.pop_back();chk(!gridVoidChanges(a,invalid,w),"invalid grid rejected");
    // Canonical Session witness: no copied or fabricated material changes.
    Session s;s.sample(Sample::Coating);
    const int width=s.lab().reference().width;
    const std::vector<FeatureWindow> windows{{0,width/3},{width/2,width}};
    chk(s.setRegions({{0,width}}),"existing user regions");
    auto stock=witness(s,windows);chk(stock.reference==stock.current&&stock.current.enclosedComponents>0,"authored enclosed region");
    chk(s.select(Mode::ALD),"virtual mode selection");
    for(unsigned i=0;i<3;++i){s.step();auto pending=witness(s,windows);
        chk(pending.pendingSurface&&pending.current==stock.current,"uncommitted proposal unchanged");}
    s.step();auto committed=witness(s,windows);
    chk(!committed.pendingSurface&&committed.committedEntries==1,"one actual committed entry");
    chk(committed.current.cells[0]>stock.current.cells[0],"actual committed material changed");
    chk(s.regions().size()==1&&s.regions()[0].end==width,"saved windows retained");
    auto saved=reopen(s);auto reopened=witness(saved,windows);
    chk(reopened.current==committed.current&&reopened.reference==committed.reference,"reopen topology exact");
    for(size_t i=0;i<windows.size();++i)
        chk(reopened.regions[i].transitions==committed.regions[i].transitions,"reopen local exact");
    s.reset();auto reset=witness(s,windows);
    chk(reset.reference==reset.current&&!reset.pendingSurface&&reset.committedEntries==0,"reset");
    std::cout<<"Virtual grid void census PASS "<<checks<<" checks; canonical solid "<<stock.current.cells[0]<<" -> "<<committed.current.cells[0]<<"\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}

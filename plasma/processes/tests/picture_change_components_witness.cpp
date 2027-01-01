// SPDX-License-Identifier: GPL-3.0-only
#include "../picture_change_components.hpp"
#include "../picture_change_rectangles.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void chk(bool b,const char* what){++checks;if(!b)throw std::runtime_error(what);}
using M=Material;
Section picture(std::initializer_list<std::string> rows){
    Section s{int(rows.begin()->size()),int(rows.size()),"Fictional colour picture",{}};
    for(const auto& row:rows){
        chk(int(row.size())==s.width,"rectangular fixture");
        for(char c:row)s.cells.push_back(c=='M'?M::Mask:c=='F'?M::Film:M::Empty);
    }
    return s;
}
std::string save(const Session& s){std::ostringstream out;s.save(out);return out.str();}
void verify(const Section& ref,const Section& now,const PictureChangeComponents& v){
    chk(v.width==ref.width&&v.height==ref.height&&v.labels.size()==ref.cells.size(),"picture identity");
    std::vector<ChangeKindCounts> counts(v.components.size()+1);
    for(std::size_t i=0;i<v.labels.size();++i){
        const auto id=v.labels[i];const int x=int(i%ref.width),y=int(i/ref.width);
        chk((id!=0)==(ref.cells[i]!=now.cells[i])&&id<=v.components.size(),"exact membership");
        if(!id)continue;
        auto& c=v.components[id-1];
        chk(c.id==id&&x>=c.left&&x<c.right&&y>=c.top&&y<c.bottom,"bounds and ID");
        auto& n=counts[id];
        if(ref.cells[i]==M::Empty)++n.additions;
        else if(now.cells[i]==M::Empty)++n.removals;
        else ++n.replacements;
        if(x+1<ref.width&&ref.cells[i+1]!=now.cells[i+1])chk(v.labels[i+1]==id,"adjacent right");
        if(y+1<ref.height&&ref.cells[i+ref.width]!=now.cells[i+ref.width])chk(v.labels[i+ref.width]==id,"adjacent lower");
    }
    for(const auto& c:v.components)chk(counts[c.id]==c.counts,"exact component count");
    for(auto& r:v.regions){
        auto overlay=pictureChangeRectangles(ref,now,std::vector<FeatureWindow>{r.window});
        chk(overlay.has_value(),"paired existing observer");
        const auto& band=overlay->regions.front();ChangeKindCounts expected{};
        for(unsigned a=0;a<material_count;++a)for(unsigned b=0;b<material_count;++b)if(a!=b){
            const auto n=band.pairs[a][b];
            if(a==unsigned(M::Empty))expected.additions+=n;
            else if(b==unsigned(M::Empty))expected.removals+=n;
            else expected.replacements+=n;
        }
        chk(r.counts==expected&&r.counts.total()==band.changed,"existing overlay reconciles exactly");
        std::vector<std::uint32_t> ids;
        for(int y=0;y<ref.height;++y)for(int x=r.window.begin;x<r.window.end;++x){
            const auto id=v.labels[std::size_t(y)*ref.width+x];if(id)ids.push_back(id);
        }
        std::sort(ids.begin(),ids.end());ids.erase(std::unique(ids.begin(),ids.end()),ids.end());
        chk(ids==r.componentIds,"regional IDs");
    }
}
PictureChangeComponents observe(const Session& s){
    auto before=save(s);
    const auto& a=s.lab().reference();const auto& b=s.lab().section();
    auto v=observePictureChangeComponents(s,std::vector<FeatureWindow>{{0,a.width}});
    chk(v&&save(s)==before,"byte-exact read-only");
    chk(v->committedEntries==s.lab().history().size()&&v->pendingSurface==(s.pendingSurface()!=nullptr),"committed metadata");
    verify(a,b,*v);return std::move(*v);
}
}
int main() try{
    const auto a=picture({".MM...","......","....M."});
    const auto b=picture({"F.F...","..F...","...F.." });
    auto r=pictureChangeComponents(a,b,std::vector<FeatureWindow>{{0,1},{2,6}});
    chk(r&&r->components==std::vector<PictureChangeComponent>{
        {1,0,0,3,2,{2,1,1}},{2,3,2,5,3,{1,1,0}}},"hand-counted mixed patches and diagonal split");
    chk(r->labels==std::vector<std::uint32_t>{1,1,1,0,0,0,0,0,1,0,0,0,0,0,0,2,2,0},"exact labels");
    chk(r->regions[0].counts==ChangeKindCounts{1,0,0}&&r->regions[0].componentIds==std::vector<std::uint32_t>{1},"left clipped count");
    chk(r->regions[1].counts==ChangeKindCounts{2,1,1}&&r->regions[1].componentIds==std::vector<std::uint32_t>{1,2},"right clipped count through unselected column");
    verify(a,b,*r);
    auto none=pictureChangeComponents(a,a,std::vector<FeatureWindow>{{0,6}});
    chk(none&&none->components.empty()&&!none->regions[0].counts.total(),"no changes");verify(a,a,*none);
    auto bad=b;bad.cells.pop_back();chk(!pictureChangeComponents(a,bad,std::vector<FeatureWindow>{{0,6}}),"invalid section");
    bad=b;bad.specimen="other";chk(!pictureChangeComponents(a,bad,std::vector<FeatureWindow>{{0,6}}),"foreign specimen");
    chk(!pictureChangeComponents(a,b,std::vector<FeatureWindow>{{0,3},{2,6}}),"overlap");
    chk(!pictureChangeComponents(a,b,std::vector<FeatureWindow>{{-1,3}}),"negative");
    chk(!pictureChangeComponents(a,b,std::vector<FeatureWindow>{{0,7}}),"outside");
    chk(!pictureChangeComponents(a,b,std::vector<FeatureWindow>{}),"empty");
    const auto grid=picture({"MMM","MMM","MMM"});
    // Exhaustive binary patterns with independent reachability via transitive
    // closure, rather than another flood-fill implementation.
    for(unsigned mask=0;mask<512;++mask){
        auto changed=grid;for(unsigned i=0;i<9;++i)if(mask&(1u<<i))changed.cells[i]=M::Film;
        auto o=pictureChangeComponents(grid,changed,std::vector<FeatureWindow>{{0,1},{1,3}});
        chk(o.has_value(),"valid binary case");verify(grid,changed,*o);
        bool reach[9][9]{};
        for(int i=0;i<9;++i)for(int j=0;j<9;++j)
            reach[i][j]=(mask&(1u<<i))&&(mask&(1u<<j))&&
                (i==j||(i/3==j/3&&(i-j==1||j-i==1))||(i-j==3||j-i==3));
        for(int k=0;k<9;++k)for(int i=0;i<9;++i)for(int j=0;j<9;++j)
            reach[i][j]=reach[i][j]||(reach[i][k]&&reach[k][j]);
        for(int i=0;i<9;++i)for(int j=0;j<9;++j)
            chk(reach[i][j]==(o->labels[i]!=0&&o->labels[i]==o->labels[j]),"exact connectivity");
    }
    Session s;s.sample(Sample::Coating);
    auto initial=observe(s);chk(initial.components.empty(),"fresh baseline");
    chk(s.select(Mode::ALD),"existing toy mode");
    for(int i=0;i<3;++i){s.step();auto p=observe(s);chk(p.pendingSurface&&p.components.empty(),"pending excluded");}
    s.step();auto committed=observe(s);
    chk(committed.committedEntries==1&&!committed.pendingSurface&&!committed.components.empty(),"actual committed picture");
    auto bytes=save(s);std::istringstream in(bytes);bool legacy=true;auto reopened=Session::load(in,legacy);
    auto again=observe(reopened);
    chk(!legacy&&save(reopened)==bytes&&again.components==committed.components&&again.labels==committed.labels,"exact reopen");
    s.reset();chk(observe(s).components.empty(),"reset");
    std::cout<<"Virtual picture change components PASS "<<checks<<" checks\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

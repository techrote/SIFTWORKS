// SPDX-License-Identifier: GPL-3.0-only
#include "../film_patch_view.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void chk(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
Section picture(std::initializer_list<std::string> rows){
    Section s{int(rows.begin()->size()),int(rows.size()),"Fictional colour picture",{}};
    for(auto& r:rows){chk(int(r.size())==s.width,"rectangular fixture");
        for(char c:r)s.cells.push_back(c=='F'?Material::Film:c=='#'?Material::Mask:Material::Empty);}
    return s;
}
std::string bytes(const Session& s){std::ostringstream out;s.save(out);return out.str();}
FilmPatchView witness(const Session& s,const std::vector<FeatureWindow>& windows){
    auto before=bytes(s);auto o=observeFilmPatches(s,windows);
    chk(o&&bytes(s)==before,"read-only observation");auto& v=*o;
    chk(v.pendingSurface==(s.pendingSurface()!=nullptr)&&v.committedEntries==s.lab().history().size(),"exact metadata");
    const auto& grid=s.lab().section();const auto& ref=s.lab().reference();
    chk(v.labels.size()==grid.cells.size()&&v.width==grid.width&&v.height==grid.height,"image identity");
    std::vector<std::uint64_t> counts(v.patches.size()+1),matches(counts.size());
    // Independent direct enumeration, not a second implementation of flood fill.
    // All orthogonal same-colour neighbors must share a nonzero ID; each reported
    // patch is also checked against its exact assigned coordinate bounds.
    for(int y=0;y<grid.height;++y)for(int x=0;x<grid.width;++x){
        const auto i=std::size_t(y)*grid.width+x,id=v.labels[i];
        chk((id!=0)==(grid.cells[i]==Material::Film),"label membership");
        chk(id<=v.patches.size(),"valid patch ID");
        if(!id)continue;
        const auto& patch=v.patches[id-1];
        chk(patch.id==id&&x>=patch.left&&x<patch.right&&y>=patch.top&&y<patch.bottom,"patch bounds");
        ++counts[id];matches[id]+=ref.cells[i]==Material::Film;
        if(x+1<grid.width&&grid.cells[i+1]==Material::Film)chk(v.labels[i+1]==id,"horizontal adjacency");
        if(y+1<grid.height&&grid.cells[i+grid.width]==Material::Film)chk(v.labels[i+grid.width]==id,"vertical adjacency");
    }
    for(auto p:v.patches)chk(counts[p.id]==p.cells&&matches[p.id]==p.alsoInReference,"component counts");
    for(auto row:v.regions){
        std::uint64_t cells=0,reference=0;std::vector<std::size_t> ids;
        for(int y=0;y<grid.height;++y)for(int x=row.window.begin;x<row.window.end;++x){
            auto i=std::size_t(y)*grid.width+x;if(!v.labels[i])continue;
            ++cells;reference+=ref.cells[i]==Material::Film;
            ids.push_back(v.labels[i]);
        }
        std::sort(ids.begin(),ids.end());ids.erase(std::unique(ids.begin(),ids.end()),ids.end());
        chk(cells==row.cells&&reference==row.alsoInReference&&ids==row.patchIds,"window direct counts/IDs");
    }
    return std::move(*o);
}
}
int main(){try{
    const auto ref=picture({"F.......",".F......","....F...","F.......","........"});
    const auto current=picture({"F......F",".FF..FFF","..FFFF..","........","F..FF..."});
    const std::vector<FeatureWindow> w{{0,3},{5,8}};
    auto r=filmPatchPicture(ref,current,w);chk(r.has_value(),"valid picture");
    chk(r->patches==std::vector<FilmPatch>{{1,0,0,1,1,1,1},{2,1,0,8,3,10,2},{3,0,4,1,5,1,0},{4,3,4,5,5,2,0}},"hand-authored patch exact IDs/bounds/counts");
    chk(r->labels==std::vector<std::size_t>{1,0,0,0,0,0,0,2, 0,2,2,0,0,2,2,2, 0,0,2,2,2,2,0,0, 0,0,0,0,0,0,0,0, 3,0,0,4,4,0,0,0},"hand-authored complete label oracle");
    chk(r->regions[0].cells==5&&r->regions[0].alsoInReference==2&&r->regions[0].patchIds==std::vector<std::size_t>{1,2,3},"left window");
    chk(r->regions[1].cells==5&&r->regions[1].alsoInReference==0&&r->regions[1].patchIds==std::vector<std::size_t>{2},"right window joined through omitted columns");
    auto full=picture({"FF","FF"});auto all=filmPatchPicture(full,full,std::vector<FeatureWindow>{{0,2}});
    chk(all&&all->patches==std::vector<FilmPatch>{{1,0,0,2,2,4,4}},"all one patch");
    auto bare=picture({"##",".."});auto none=filmPatchPicture(bare,bare,std::vector<FeatureWindow>{{0,2}});
    chk(none&&none->patches.empty()&&none->regions[0].patchIds.empty()&&!none->regions[0].cells,"other colours alone ignored");
    auto diagonal=picture({"F.",".F"});auto d=filmPatchPicture(diagonal,diagonal,std::vector<FeatureWindow>{{0,2}});
    chk(d&&d->patches.size()==2,"diagonal is not joined");
    auto other=current;other.specimen="Different image";chk(!filmPatchPicture(ref,other,w),"different image refused");
    other=current;other.cells.pop_back();chk(!filmPatchPicture(ref,other,w),"invalid image refused");
    chk(!filmPatchPicture(ref,current,std::vector<FeatureWindow>{{0,5},{4,8}}),"overlap refused");
    chk(!filmPatchPicture(ref,current,std::vector<FeatureWindow>{{0,9}}),"out of range refused");
    chk(!filmPatchPicture(ref,current,std::vector<FeatureWindow>{{-1,3}}),"negative window refused");
    chk(!filmPatchPicture(ref,current,std::vector<FeatureWindow>{{2,2}}),"empty window refused");
    chk(!filmPatchPicture(ref,current,std::vector<FeatureWindow>{}),"no windows refused");
    // The standard toy Session fixture uses existing demonstration actions only.
    Session s;s.sample(Sample::Coating);
    auto width=s.lab().section().width;std::vector<FeatureWindow> windows{{0,width/3},{width/2,width}};
    chk(s.setRegions({{0,width}}),"operator retained window");
    auto start=witness(s,windows);chk(start.patches.empty(),"fresh picture has no patches");
    chk(s.select(Mode::ALD),"existing toy selection");
    for(unsigned i=0;i<3;++i){s.step();auto pending=witness(s,windows);
        chk(pending.pendingSurface&&pending.labels==start.labels&&pending.patches==start.patches,"pending proposal invisible");}
    s.step();auto committed=witness(s,windows);
    chk(!committed.pendingSurface&&committed.committedEntries==1&&!committed.patches.empty(),"actual committed coloured cells");
    chk(s.regions().size()==1&&s.regions()[0].end==width,"operator window unchanged");
    auto savedBytes=bytes(s);std::istringstream in(savedBytes);bool legacy=true;auto saved=Session::load(in,legacy);
    chk(!legacy&&bytes(saved)==savedBytes,"exact canonical reopen");
    auto reopened=witness(saved,windows);chk(reopened.labels==committed.labels&&reopened.patches==committed.patches,"reopen exact segmentation");
    for(std::size_t i=0;i<windows.size();++i)chk(reopened.regions[i].patchIds==committed.regions[i].patchIds&&reopened.regions[i].cells==committed.regions[i].cells,"reopen exact window");
    s.reset();auto reset=witness(s,windows);chk(reset.labels==start.labels&&!reset.pendingSurface&&!reset.committedEntries,"reset exact");
    std::cout<<"Virtual film patch picture PASS "<<checks<<" checks; actual committed picture contains "<<committed.patches.size()<<" colour patches\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}

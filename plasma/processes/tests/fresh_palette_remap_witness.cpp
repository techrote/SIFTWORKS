// SPDX-License-Identifier: GPL-3.0-only
#include "../../app/fresh_picture_authoring.hpp"
#include <iostream>
#include <limits>
using namespace sift::plasma;
using namespace sift::plasma::examples;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
void oracle(const Section& src,const PaletteRemap& m,const PaletteRemapPreview& p){
    Counts before{},after{};
    PaletteTransitionCounts table{};
    std::size_t selected=0,changed=0;
    check(p.mapping==m&&p.picture.valid()&&p.picture.specimen==src.specimen&&p.picture.damage.empty()&&
        p.picture.width==src.width&&p.picture.height==src.height,"shape/title preserved");
    for(int y=0;y<src.height;++y)for(int x=0;x<src.width;++x){
        const auto old=src.at(x,y);
        const bool inside=x>=m.rect.x&&y>=m.rect.y&&x-m.rect.x<m.rect.width&&y-m.rect.y<m.rect.height;
        const auto want=inside?m.colours[unsigned(old)]:old;
        check(p.picture.at(x,y)==want,"immutable palette substitution and outside preservation");
        check((old==Material::Empty)==(want==Material::Empty),"occupancy exact");
        ++before[unsigned(old)];++after[unsigned(want)];
        if(inside){++selected;++table[unsigned(old)][unsigned(want)];}
        if(old!=want)++changed;
    }
    check(p.before==before&&p.after==after&&p.transitions==table,"exact independent transition ledger");
    check(p.selected==selected&&p.changed==changed,"selected and changed counts");
    for(unsigned i=0;i<material_count;++i){
        auto want=before[i];
        for(unsigned j=0;j<material_count;++j){want-=table[i][j];want+=table[j][i];}
        check(after[i]==want,"whole picture colour accounting");
    }
}
}
int main()try{
    using M=Material;
    const Section source{4,3,"Toy picture remap",{M::Empty,M::InP,M::Mask,M::Film,M::SiC,M::GaN,M::AlGaN,M::Si,
        M::Empty,M::Mask,M::InP,M::Film}};
    unsigned cases=0;
    for(int y=0;y<source.height;++y)for(int x=0;x<source.width;++x)
      for(int h=1;h<=source.height-y;++h)for(int w=1;w<=source.width-x;++w)
        for(unsigned k=1;k<material_count;++k){
            PaletteRemap m{{x,y,w,h}};
            // Permutation rotations exercise simultaneous colour cycles.
            for(unsigned i=1;i<material_count;++i)m.colours[i]=M(1+(i+k)%7);
            auto p=previewFreshPaletteRemap(source,m);
            check(bool(p),"valid preview");
            oracle(source,m,*p);
            check(bool(acceptFreshPaletteRemap(source,source,*p,m)),"unchanged exact review accepted");
            ++cases;
        }
    PaletteRemap swap{{0,0,4,3}};swap.colours[1]=M::Mask;swap.colours[2]=M::InP;
    auto p=previewFreshPaletteRemap(source,swap);
    check(p&&p->changed==4&&p->picture.at(1,0)==M::Mask&&p->picture.at(2,0)==M::InP,"swap is simultaneous, not sequential");
    PaletteRemap merge{{0,0,4,3}};merge.colours[1]=M::Mask;
    auto merged=previewFreshPaletteRemap(source,merge);check(merged&&merged->changed==2&&merged->after[1]==0&&merged->after[2]==4,"many-to-one merge and ledger");
    oracle(source,merge,*merged);
    auto bad=swap;bad.colours[0]=M::Film;check(!previewFreshPaletteRemap(source,bad),"cannot fill Empty");
    bad=swap;bad.colours[1]=M::Empty;check(!previewFreshPaletteRemap(source,bad),"cannot erase occupied");
    bad=swap;bad.colours[2]=M::Count;check(!previewFreshPaletteRemap(source,bad),"invalid palette refused");
    bad=swap;bad.rect.x=std::numeric_limits<int>::max();check(!previewFreshPaletteRemap(source,bad),"overflow refusal");
    bad=swap;bad.rect.width=-1;check(!previewFreshPaletteRemap(source,bad),"negative rectangle refusal");
    auto malformed=source;malformed.damage.assign(12,0);check(!previewFreshPaletteRemap(malformed,swap),"severity refused");
    malformed=source;malformed.cells[0]=M::Count;check(!previewFreshPaletteRemap(malformed,swap),"invalid original colour refused");
    malformed=source;malformed.cells.pop_back();check(!previewFreshPaletteRemap(malformed,swap),"invalid original shape refused");
    auto stale=source;stale.specimen+=" amended";check(!acceptFreshPaletteRemap(source,stale,*p,swap),"stale title refused");
    stale=source;stale.cells.back()=M::Si;check(!acceptFreshPaletteRemap(source,stale,*p,swap),"stale pixel refused");
    auto forged=*p;++forged.transitions[1][2];check(!acceptFreshPaletteRemap(source,source,forged,swap),"forged ledger refusal");
    bad=swap;bad.colours[3]=M::Mask;check(!acceptFreshPaletteRemap(source,source,*p,bad),"changed map refused");
    auto big=Section{512,512,"Large fictional palette",std::vector<M>(512*512,M::Empty)};
    for(std::size_t i=0;i<big.cells.size();++i)big.cells[i]=M(i%material_count);
    auto map=swap;map.rect={0,0,512,512};auto large=previewFreshPaletteRemap(big,map);
    check(large&&large->changed==65536&&large->selected==262144,"maximum swap exact");
    oracle(big,map,*large);
    Session s;const auto initial=pictureSnapshot(s);auto d=FreshPictureDraft::begin(s);check(bool(d),"fresh draft");
    check(d->addClipboard({*encodePictureClipboard(source),0,0,MotifPaste::ReplaceAll,true}),"stage toy picture");
    const auto before=d->preview()->picture;
    PaletteRemap rectSwap=swap;rectSwap.rect={1,0,2,2};
    auto review=previewFreshPaletteRemap(before,rectSwap);
    check(review&&review->changed==2&&d->stagePaletteRemap(before,*review,rectSwap),"stage reviewed remap as one stamp");
    check(d->operations().size()==2&&d->preview()->picture==review->picture&&pictureSnapshot(s)==initial,"exact staged result and live isolation");
    check(d->undo()&&d->preview()->picture==before&&d->canRedo(),"undo exact");
    check(!d->stagePaletteRemap(before,*review,swap)&&d->canRedo(),"changed submitted mapping preserves redo");
    check(d->redo()&&d->preview()->picture==review->picture&&!d->canRedo(),"redo exact");
    check(!d->stagePaletteRemap(before,*review,rectSwap),"stale draft source rejected");
    PaletteRemap identity{{0,0,4,3}};auto same=previewFreshPaletteRemap(d->preview()->picture,identity);
    check(same&&!same->changed&&!d->stagePaletteRemap(d->preview()->picture,*same,identity),"no-op not staged");
    check(!d->accept(s,false)&&pictureSnapshot(s)==initial,"explicit acceptance");
    Session other;other.knob(0,35);const auto otherBytes=pictureSnapshot(other);
    check(!d->accept(other,true)&&pictureSnapshot(other)==otherBytes,"stale ordinary fresh state refused");
    check(d->accept(s,true)&&s.lab().reference().cells==review->picture.cells&&s.lab().reference()==s.lab().section()
        &&s.lab().tick()==0&&s.lab().history().empty()&&s.lab().ledger()==Ledger{},"accepted fresh picture without artificial history");
    const auto saved=pictureSnapshot(s);std::istringstream ss(saved);bool legacy=true;auto reopened=Session::load(ss,legacy);
    check(!legacy&&pictureSnapshot(reopened)==saved,"canonical save/reopen exact");
    reopened.reset();check(reopened.lab().reference()==s.lab().reference()&&reopened.lab().section()==s.lab().reference(),"reset exact");
    std::cout<<"Virtual palette remap PASS "<<checks<<" checks, "<<cases<<" bounded mapping cases, maximum "<<large->changed
        <<" changed pixels; reviewed staged swap "<<review->changed<<" pixels.\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

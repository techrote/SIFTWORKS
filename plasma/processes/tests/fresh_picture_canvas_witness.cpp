// SPDX-License-Identifier: GPL-3.0-only
#include "../../examples/fresh_picture_canvas.hpp"
#include "../../examples/layer_gallery.hpp"
#include "../../app/session.hpp"
#include <limits>
#include <iostream>
#include <sstream>
using namespace sift::plasma;
using namespace sift::plasma::examples;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
std::string save(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Session fresh(const Section& s){Lab l(s);std::ostringstream out;l.save(out);std::istringstream in(out.str());bool legacy=false;
    auto loaded=Session::load(in,legacy);check(legacy&&loaded.lab().reference()==s,"exact fresh reference");return loaded;}
void oracle(const Section& s,CanvasFrame f,const CanvasPreview& p){
    Counts retained{},discarded{};
    std::uint64_t emptyPadding=0,occupiedDiscarded=0;
    check(p.picture.valid()&&p.picture.width==f.width&&p.picture.height==f.height&&p.frame==f,"shape and frame");
    check(p.picture.specimen==s.specimen&&p.picture.damage.empty(),"title and severity");
    // Independent destination-ordered traversal and source-ordered discarded
    // census, not the implementation's intersection rectangle arithmetic.
    for(int y=0;y<f.height;++y)for(int x=0;x<f.width;++x){
        auto m=Material::Empty;
        if(s.inside(x+f.x,y+f.y)){m=s.at(x+f.x,y+f.y);++retained[unsigned(m)];}
        else ++emptyPadding;
        check(p.picture.at(x,y)==m,"exact destination pixel");
    }
    for(int y=0;y<s.height;++y)for(int x=0;x<s.width;++x){
        if(p.picture.inside(x-f.x,y-f.y))continue;
        auto m=s.at(x,y);++discarded[unsigned(m)];
        occupiedDiscarded+=m!=Material::Empty;
    }
    check(retained==p.retained&&discarded==p.discarded,"per-colour ledgers");
    check(emptyPadding==p.emptyPadding&&occupiedDiscarded==p.occupiedDiscarded,"padding and occupied crop");
    auto old=s.count(),now=p.picture.count();
    for(unsigned i=0;i<material_count;++i){
        check(old[i]==retained[i]+discarded[i],"entire old colour accounted");
        check(now[i]==retained[i]+(i==unsigned(Material::Empty)?emptyPadding:0),"entire new colour accounted");
    }
}
}
int main()try{
    using M=Material;
    const Section src{3,3,"Fictional reframe card",{M::Empty,M::InP,M::Mask,M::Film,M::SiC,M::GaN,M::AlGaN,M::Si,M::Empty}};
    unsigned cases=0;
    for(int w=1;w<=5;++w)for(int h=1;h<=5;++h)
      for(int x=-5;x<=3;++x)for(int y=-5;y<=3;++y){
        CanvasFrame f{x,y,w,h};
        auto p=previewFreshCanvas(src,f);
        bool intersects=false;
        for(int yy=0;yy<h;++yy)for(int xx=0;xx<w;++xx)intersects|=src.inside(x+xx,y+yy);
        check(bool(p)==intersects,"overlap required");
        if(!p)continue;
        ++cases;oracle(src,f,*p);
        check(bool(acceptFreshCanvas(src,src,f))==(p->occupiedDiscarded==0),"default protects occupied pixels");
        check(bool(acceptFreshCanvas(src,src,f,CanvasCropPolicy::AllowReviewedOccupiedCrop)),"explicit reviewed crop");
      }
    auto expanded=previewFreshCanvas(src,{-2,-1,7,5});
    check(expanded&&expanded->emptyPadding==26&&expanded->occupiedDiscarded==0,"explicit transparent padding");
    check(expanded->picture.at(2,1)==M::Empty&&expanded->picture.at(3,1)==M::InP&&expanded->picture.at(4,3)==M::Empty,"offset direction");
    auto cropped=previewFreshCanvas(src,{1,1,2,2});
    check(cropped&&cropped->occupiedDiscarded==4&&cropped->discarded[unsigned(M::Empty)]==1,"known occupied crop census");
    auto changed=src;changed.cells.back()=M::Mask;
    check(!acceptFreshCanvas(src,changed,{0,0,3,3}),"whole source stale");
    auto renamed=src;renamed.specimen+=" renamed";check(!acceptFreshCanvas(src,renamed,{0,0,3,3}),"stale title");
    auto severity=src;severity.damage.assign(9,0);check(!previewFreshCanvas(severity,{0,0,3,3}),"aligned severity refused");
    auto invalid=src;invalid.cells.pop_back();check(!previewFreshCanvas(invalid,{0,0,3,3}),"malformed source refused");
    invalid=src;invalid.cells[0]=M::Count;check(!previewFreshCanvas(invalid,{0,0,3,3}),"palette invalid refused");
    for(auto f:{CanvasFrame{0,0,0,3},CanvasFrame{0,0,513,3},CanvasFrame{0,0,3,0},CanvasFrame{0,0,3,513},
        CanvasFrame{std::numeric_limits<int>::min(),0,3,3},CanvasFrame{0,std::numeric_limits<int>::max(),3,3},
        CanvasFrame{3,0,3,3},CanvasFrame{-3,0,3,3}})
      check(!previewFreshCanvas(src,f),"invalid/overflow/no overlap frame refused");
    check(!acceptFreshCanvas(src,src,{0,0,3,3},static_cast<CanvasCropPolicy>(99)),"invalid policy");
    Section maximum{512,512,"Maximum fictional colour picture",std::vector<M>(512*512,M::Film)};
    auto max=previewFreshCanvas(maximum,{-1,-1,512,512});
    check(max&&max->emptyPadding==1023&&max->occupiedDiscarded==1023&&max->retained[unsigned(M::Film)]==511u*511u,"maximum exact occupancy");
    check(!acceptFreshCanvas(maximum,maximum,{-1,-1,512,512}),"maximum crop default refused");
    auto base=layerGallery();
    auto pad=acceptFreshCanvas(base,base,{-4,-3,base.width+8,base.height+3});
    check(pad&&pad->occupiedDiscarded==0&&pad->emptyPadding==std::uint64_t(80*47-72*44),"real gallery padded");
    oracle(base,pad->frame,*pad);
    auto s=fresh(pad->picture);
    check(s.lab().section()==pad->picture&&s.lab().history().empty()&&s.lab().ledger()==Ledger{}&&s.lab().balanced(),"fresh state no artificial history");
    const auto saved=save(s);std::istringstream in(saved);bool legacy=true;auto reopen=Session::load(in,legacy);
    check(!legacy&&save(reopen)==saved,"canonical exact reopen");
    s.step();reopen.step();
    check(s.lab().balanced()&&s.lab().ledger().emittedEtch>0&&s.lab().ledger().acceptedEtch>0&&save(s)==save(reopen),"ordinary committed toy operation");
    check(s.lab().reference()==pad->picture&&s.lab().history().size()==1,"canonical reference and real commit");
    const auto edits=s.lab().ledger().acceptedEtch;
    s.reset();check(s.lab().section()==pad->picture&&s.lab().history().empty()&&s.lab().ledger()==Ledger{},"reset retains reframed reference");
    std::cout<<"Virtual fresh picture canvas PASS "<<checks<<" checks, "<<cases<<" intersecting small frames, padded gallery "<<pad->emptyPadding<<" cells; ordinary committed toy edits "<<edits<<".\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

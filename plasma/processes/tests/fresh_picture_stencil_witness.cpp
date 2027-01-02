// SPDX-License-Identifier: GPL-3.0-only
#include "../../examples/fresh_picture_stencil.hpp"
#include "../../examples/layer_gallery.hpp"
#include "../../app/session.hpp"
#include <iostream>
#include <sstream>
#include <limits>
using namespace sift::plasma;
using namespace sift::plasma::examples;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
std::string save(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Session fresh(const Section& s){Lab lab(s);std::ostringstream o;lab.save(o);std::istringstream i(o.str());bool legacy=false;auto r=Session::load(i,legacy);check(legacy&&r.lab().reference()==s&&r.lab().section()==s,"canonical new reference import");return r;}
}
int main() try{
    Section chart{7,5,"Fictional colour card",std::vector<Material>(35,Material::Empty)};
    const auto original=chart;
    const std::array<PictureStroke,4> strokes{{
       {1,1,5,3,StencilShape::Ellipse,Material::Film,std::nullopt,false},
       {0,0,3,3,StencilShape::Diamond,Material::Mask,Material::Empty,true},
       {2,2,3,1,StencilShape::Rectangle,Material::Empty,Material::Film,false},
       {3,2,1,1,StencilShape::Rectangle,Material::Film,Material::Empty,true}}};
    auto p=previewFreshPicture(chart,strokes);check(p.has_value()&&chart==original,"immutable source");
    // Hand chart: ellipse 3/5/3; mirrored diamond 2x5; only six hit empty;
    // erase centre three, restore one once (mirror intersects itself).
    check(p->strokes[0].footprint==11&&p->strokes[0].matched==11&&p->strokes[0].changed==11,"ellipse exact 3/5/3");
    check(p->strokes[1].footprint==10&&p->strokes[1].matched==6&&p->strokes[1].changed==6,"mirrored diamond filtered against prior draft");
    check(p->strokes[2].changed==3&&p->strokes[3].footprint==1&&p->strokes[3].changed==1,"ordered erase and mirror union");
    check(p->changedCoordinates==15&&p->after[unsigned(Material::Film)]==9&&p->after[unsigned(Material::Mask)]==6,"net changed count distinct from cumulative writes");
    check(p->picture.at(3,2)==Material::Film&&p->picture.at(2,2)==Material::Empty&&p->picture.at(4,2)==Material::Empty,"explicit centre geometry");
    auto stale=chart;stale.cells[0]=Material::Mask;check(!acceptFreshPicture(chart,stale,strokes),"stale source rejected");
    auto accepted=acceptFreshPicture(chart,chart,strokes);check(accepted&&accepted->picture==p->picture,"explicit same-source acceptance");
    auto bad=strokes;bad[3].width=std::numeric_limits<int>::max();check(!previewFreshPicture(chart,bad)&&chart==original,"later invalid stroke refuses whole transaction");
    bad=strokes;bad[0].shape=static_cast<StencilShape>(99);check(!previewFreshPicture(chart,bad),"invalid shape rejected");
    bad=strokes;bad[0].match=Material::Count;check(!previewFreshPicture(chart,bad),"invalid filter rejected");
    bad=strokes;bad[0].paint=Material::Count;check(!previewFreshPicture(chart,bad),"invalid paint rejected");
    bad=strokes;bad[0].x=-1;check(!previewFreshPicture(chart,bad),"negative origin rejected");
    auto damage=chart;damage.damage.assign(chart.cells.size(),0);check(!previewFreshPicture(damage,strokes),"severity plane refused, never discarded");
    std::vector<PictureStroke> excess(maxPictureStrokes+1);check(!previewFreshPicture(chart,excess),"work bound");
    auto empty=previewFreshPicture(chart,{});check(empty&&empty->changedCoordinates==0&&empty->picture==chart,"empty edit no-op");
    Section maximum{512,512,"Maximum fictional colour card",std::vector<Material>(512*512,Material::Empty)};
    std::array<PictureStroke,2> cancelWrites{{{0,0,512,512,StencilShape::Rectangle,Material::Mask,std::nullopt,true},
        {0,0,512,512,StencilShape::Rectangle,Material::Empty,Material::Mask,true}}};
    auto cancelled=previewFreshPicture(maximum,cancelWrites);
    check(cancelled&&cancelled->picture==maximum&&cancelled->changedCoordinates==0&&
          cancelled->strokes[0].footprint==512u*512u&&cancelled->strokes[0].changed==512u*512u&&
          cancelled->strokes[1].changed==512u*512u,"maximum mirrored footprint union and cancelled writes zero net");
    std::vector<PictureStroke> limit(maxPictureStrokes,{0,0,1,1,StencilShape::Rectangle,Material::Mask,Material::Film,false});
    auto filtered=previewFreshPicture(chart,limit);check(filtered&&filtered->strokes.size()==maxPictureStrokes&&filtered->changedCoordinates==0&&filtered->strokes.back().matched==0,"exact stroke bound and no eligible colour no-op");
    // Real canonical drawing. Independent cutout, mirrored colour accent and
    // filtered colour edit; no physical units or process-specific prescription.
    const auto base=layerGallery();const std::array<PictureStroke,3> geometry{{
      {14,16,10,7,StencilShape::Diamond,Material::Empty,Material::GaN,false},
      {6,8,7,3,StencilShape::Ellipse,Material::Mask,Material::Empty,true},
      {29,22,7,4,StencilShape::Rectangle,Material::AlGaN,Material::GaN,false}}};
    auto preview=previewFreshPicture(base,geometry);check(preview&&preview->changedCoordinates>0,"new edited gallery picture");
    for(std::size_t i=0;i<base.cells.size();++i){auto x=int(i%base.width),y=int(i/base.width);bool exterior=true;for(auto r:geometry)exterior&=!(x>=r.x&&x<r.x+r.width&&y>=r.y&&y<r.y+r.height)&&!(r.mirror&&base.width-1-x>=r.x&&base.width-1-x<r.x+r.width&&y>=r.y&&y<r.y+r.height);if(exterior)check(base.cells[i]==preview->picture.cells[i],"unselected coordinate unchanged");}
    auto s=fresh(preview->picture);auto control=fresh(base);const auto initial=save(s);check(s.lab().ledger().acceptedEtch==0&&s.lab().ledger().acceptedFilm==0&&s.lab().history().empty(),"geometry authoring not process history");
    std::istringstream in(initial);bool legacy=true;auto restored=Session::load(in,legacy);check(!legacy&&save(restored)==initial,"canonical saved edited reference exact");
    s.step();restored.step();control.step();check(save(s)==save(restored)&&s.lab().balanced()&&control.lab().balanced(),"ordinary toy step exact after reopen");
    check(s.lab().reference()==preview->picture&&control.lab().reference()==base,"separate references remain authoritative");
    check(s.lab().tick()==1&&s.lab().history().size()==1&&s.lab().ledger().acceptedEtch>0,"one actual ordinary toy step with accepted cells");
    s.reset();check(s.lab().section()==preview->picture&&s.lab().history().empty(),"reset retains edited reference, not stock preset");
    std::cout<<"Virtual fresh picture stencil PASS "<<checks<<" checks; net edited coordinates "<<preview->changedCoordinates<<"; shape, mirror, ordered filters, atomic refusal, exact save/reset.\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

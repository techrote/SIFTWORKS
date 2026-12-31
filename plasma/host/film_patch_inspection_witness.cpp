// SPDX-License-Identifier: GPL-3.0-only
#include "app/film_patch_inspection.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void require(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
std::string snapshot(const Session& s){std::ostringstream out;s.save(out);return out.str();}
Session reopen(const std::string& bytes){std::istringstream in(bytes);bool legacy=false;auto out=Session::load(in,legacy);require(!legacy,"exact current session");return out;}
}
int main() try{
    FilmPatchInspection ui;
    Session s;
    const auto initial=snapshot(s);
    require(ui.view(s)==nullptr&&ui.builds()==0,"off by default and no rebuild");
    ui.toggle();
    const auto* empty=ui.view(s);
    require(empty&&empty->regions.size()==1&&s.regions().empty(),"whole-image fallback is view-only");
    require(empty->regions[0].window.begin==0&&empty->regions[0].window.end==s.lab().section().width,"fallback extent");
    require(ui.builds()==1&&snapshot(s)==initial,"initial view doesn't mutate");
    require(!ui.selectPixel(s,10,20,100,60,9,20)&&!ui.selectPixel(s,10,20,100,60,110,20)&&!ui.selectPixel(s,10,20,0,60,10,20),"exterior and degenerate hit rejected");
    require(s.select(Mode::ReferenceDeposit),"ordinary existing film operation");
    s.step();
    const auto committed=snapshot(s);
    auto* v=ui.view(s);
    require(v&&!v->patches.empty()&&v->committedEntries==s.lab().history().size()&&!v->pendingSurface&&ui.builds()==2,"committed real film picture");
    const std::vector<processes::FeatureWindow> whole{{0,v->width}};
    const auto direct=processes::observeFilmPatches(s,whole);
    require(direct&&direct->labels==v->labels&&direct->patches==v->patches,"same real picture diagnostic");
    const auto labels=v->labels;const auto patches=v->patches;
    const auto first=std::find_if(labels.begin(),labels.end(),[](auto id){return id!=0;});
    const auto blank=std::find(labels.begin(),labels.end(),0);
    require(first!=labels.end()&&blank!=labels.end(),"have both film and nonfilm");
    const auto cell=std::size_t(first-labels.begin()),bcell=std::size_t(blank-labels.begin());
    const int left=17,top=31,w=v->width*3,h=v->height*2;
    const int x=left+int(cell%v->width)*3+1,y=top+int(cell/v->width)*2+1;
    require(FilmPatchInspection::pixelCell(*v,left,top,w,h,x,y)==cell,"scaled visible pixel maps to actual cell");
    require(ui.selectPixel(s,left,top,w,h,x,y)&&ui.selected(*v)&&ui.selected(*v)->id==*first,"clicked actual committed Film patch");
    require(!ui.selectPixel(s,left,top,w,h,left-1,y)&&ui.selected(*v)->id==*first,"outside click preserves selection");
    require(ui.selectPixel(s,left,top,w,h,left+int(bcell%v->width)*3,top+int(bcell/v->width)*2)&&!ui.selected(*v),"nonfilm clears selection");
    require(ui.selectPixel(s,left,top,w,h,x,y)&&ui.selected(*v),"restore inspection");
    for(unsigned i=0;i<12;++i)require(ui.view(s)->labels==labels&&ui.builds()==2,"unchanged repaint uses same labels");
    require(snapshot(s)==committed,"selection and repeated view don't change committed state");
    const int half=v->width/2;require(s.setRegions({{0,half},{half,v->width}}),"explicit authored windows");
    v=ui.view(s);
    require(ui.builds()==3&&v->labels==labels&&v->patches==patches&&v->regions.size()==2&&ui.selected(*v),"region-only rebuild retains full-picture selection");
    const auto detail=FilmPatchInspection::describe(*v,*ui.selected(*v));
    require(detail.find("same-colour original coordinates")!=std::string::npos&&detail.find("window none")==std::string::npos,"selection shows exact picture region membership, not provenance");
    const auto regional=snapshot(s);
    s=reopen(regional);v=ui.view(s);
    require(ui.builds()==4&&v->labels==labels&&!ui.selected(*v)&&snapshot(s)==regional,"same tick reopen invalidates old selection/cache identity");
    s.step();v=ui.view(s);require(ui.builds()==5&&!ui.selected(*v),"committed step invalidates selection");
    s.reset();v=ui.view(s);require(ui.builds()==6&&v->patches.empty(),"fresh reset drops old picture");
    s.sample(Sample::Coating);v=ui.view(s);require(ui.builds()==7&&!ui.selected(*v),"equal-tick specimen replacement refreshes");
    require(s.select(Mode::ALD),"ordinary existing cyclic picture source");
    const auto beforePending=snapshot(s);
    const auto baseView=*ui.view(s);const auto builds=ui.builds();
    s.step();const auto pending=snapshot(s);v=ui.view(s);
    require(pending!=beforePending&&s.pendingSurface()&&v->pendingSurface&&v->labels==baseView.labels&&ui.builds()==builds,"pending phase flag refreshes with no committed-picture rebuild");
    require(v->committedEntries==baseView.committedEntries&&snapshot(s)==pending,"pending picture excludes uncommitted changes");
    ui.toggle();require(!ui.view(s)&&ui.builds()==builds,"toggle off skips model inspection");
    ui.toggle();require(ui.view(s)->pendingSurface&&ui.builds()==builds,"toggle on retains cached committed picture and fresh flag");
    for(unsigned i=0;i<4&&s.pendingSurface();++i)s.step();
    v=ui.view(s);
    require(!v->pendingSurface&&v->committedEntries>baseView.committedEntries&&!v->patches.empty()&&ui.builds()==builds+1,"commit rebuilt actual picture exactly once");
    const auto final=snapshot(s);require(ui.view(s)&&snapshot(s)==final,"postcommit inspection read-only");
    std::cout<<"Film patch inspection PASS "<<checks<<" checks, "<<ui.builds()<<" builds; committed picture, pending exclusion, scaled hit and revision-scoped selection. Not a Win32/GDI or equipment test.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"Film patch inspection FAIL "<<checks<<": "<<e.what()<<'\n';return 1;}

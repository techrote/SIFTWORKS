// SPDX-License-Identifier: GPL-3.0-only
#include "app/paired_picture_inspection.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void need(bool b,const char* msg){++checks;if(!b)throw std::runtime_error(msg);}
std::string bytes(const Session& s){std::ostringstream out;s.save(out);return out.str();}
}
int main()try{
    Session s;examples::GalleryDrawing drawing;drawing.right=drawing.left;
    need(s.authorGallery(drawing),"actual authored picture fixture");
    const auto initial=bytes(s);PairedPictureInspection inspector;
    need(!inspector.enabled()&&!inspector.view(s)&&inspector.builds()==0,"view off by default");
    auto suggestion=defaultPairPlan(s);need(suggestion&&validPairPlan(*suggestion,s.lab().reference().width)&&bytes(s)==initial,"defaults are editable read-only suggestions, not applied");
    const auto plan=parsePairPlan("9","45","18",s.lab().reference().width,false);
    need(plan&&inspector.configure(s,*plan)&&inspector.enabled()&&inspector.builds()==1,"explicit plan accepted");
    const auto* v=inspector.view(s);need(v&&v->pairs.size()==792&&v->equality[0]==792,"actual matched picture view");
    need(v->committedEntries==0&&!v->pendingSurface&&bytes(s)==initial,"view leaves canonical save unchanged");
    for(int y=0;y<v->height;++y)for(int x=0;x<v->width;++x){
        auto a=PairedPictureInspection::coordinateAt(*v,9+x,y),b=PairedPictureInspection::coordinateAt(*v,45+x,y);
        need(a&&b&&a->index==b->index&&a->leftX==9+x&&a->rightX==45+x&&a->row==y,"forward left/right visible mapping");
    }
    need(!PairedPictureInspection::coordinateAt(*v,0,0)&&!PairedPictureInspection::coordinateAt(*v,27,0)&&!PairedPictureInspection::coordinateAt(*v,63,0)&&!PairedPictureInspection::coordinateAt(*v,9,-1)&&!PairedPictureInspection::coordinateAt(*v,9,v->height),"outside/gap and row boundary refused");
    for(const auto& bad:std::vector<std::array<std::string,3>>{{"9","20","18"},{"45","9","18"},{"9","63","18"},{"-1","45","18"},{"9","45","0"},{"9x","45","18"},{"9","45","999999999999999999999"}})
        need(!parsePairPlan(bad[0],bad[1],bad[2],72,false),"invalid dialog values refused");
    need(!parsePairPlan("0","1","1",1,false),"too narrow image refuses pair");
    need(!inspector.configure(s,PairPlan{{9,27},{26,44}})&&inspector.builds()==1&&inspector.view(s)->equality[0]==792,"invalid edit retains old view");
    for(unsigned i=0;i<12;++i)need(inspector.view(s)->equality[0]==792&&inspector.builds()==1,"unchanged repaint reuses actual pair labels");
    const auto reflected=parsePairPlan("9","45","18",72,true);
    need(reflected&&inspector.configure(s,*reflected)&&inspector.builds()==2,"manual reflected pair edit");
    v=inspector.view(s);need(v->equality[3]==30&&std::string(PairedPictureInspection::orientationName(*v))=="Reflected","explicit orientation changes correspondence, no automatic best-fit");
    auto a=PairedPictureInspection::coordinateAt(*v,9,1),b=PairedPictureInspection::coordinateAt(*v,62,1);
    need(a&&b&&a->index==b->index&&a->rightX==62&&b->leftX==9,"reflected pair uses opposite right edge");
    const auto detail=PairedPictureInspection::detail(*v,*a),summary=PairedPictureInspection::summary(*v);
    need(detail.find("L(9,1) / R(62,1)")!=std::string::npos&&detail.find("changed L/R")!=std::string::npos&&summary.find("violet neither 30")!=std::string::npos,"user-facing summary and hover coordinate text");
    need(bytes(s)==initial,"editing visual comparison never edits canonical session");
    need(s.setRegions({{0,12},{24,36}}),"independent measurement window edit");
    auto regional=bytes(s);v=inspector.view(s);
    need(v&&v->left.begin==9&&v->right.begin==45&&inspector.builds()==2&&bytes(s)==regional,"region edits do not silently change explicit picture plan");
    suggestion=defaultPairPlan(s);need(suggestion&&suggestion->left.begin==0&&suggestion->right.begin==24,"only explicit editor defaults may seed from equal saved windows");
    s.step();const auto committed=bytes(s);v=inspector.view(s);
    need(v&&v->committedEntries==s.lab().history().size()&&inspector.builds()==3&&bytes(s)==committed,"ordinary actual commit rederived once");
    const auto direct=observePairedPicture(s,reflected->left,reflected->right,reflected->orientation);
    need(direct&&v->pairs==direct->pairs&&v->equality==direct->equality&&v->changed==direct->changed,"app is exact diagnostic consumer");
    s.sample(Sample::Coating);need(!inspector.view(s)&&!inspector.enabled(),"different reference clears stale explicit plan");
    const auto p=parsePairPlan("0","24","12",s.lab().reference().width,false);
    need(p&&inspector.configure(s,*p),"configure separate picture");
    need(s.select(Mode::ALD),"existing ordinary pending proposal fixture");
    const auto before=*inspector.view(s);const auto builds=inspector.builds();s.step();const auto pending=bytes(s);v=inspector.view(s);
    need(v&&v->pendingSurface&&v->pairs==before.pairs&&v->committedEntries==before.committedEntries&&inspector.builds()==builds&&bytes(s)==pending,"uncommitted proposal excluded without geometry/cache edit");
    need(PairedPictureInspection::summary(*v).find("pending excluded")!=std::string::npos,"visible pending cue");
    for(unsigned i=0;i<4&&s.pendingSurface();++i)s.step();
    const auto post=bytes(s);v=inspector.view(s);
    need(v&&!v->pendingSurface&&v->committedEntries>before.committedEntries&&inspector.builds()==builds+1&&bytes(s)==post,"actual committed update visible once only");
    inspector.clear();need(!inspector.view(s)&&!inspector.enabled()&&bytes(s)==post,"turn off leaves exact session and skips inspection");
    std::cout<<"Paired picture inspection PASS "<<checks<<" checks, "<<inspector.builds()<<" cache builds; actual committed labels, strict explicit input, reflected mapping and pending exclusion. Fictional picture view only.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<checks<<": "<<e.what()<<'\n';return 1;}

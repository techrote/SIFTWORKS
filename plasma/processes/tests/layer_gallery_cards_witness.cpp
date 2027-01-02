// SPDX-License-Identifier: GPL-3.0-only
#include "../../app/experiment_card.hpp"
#include "../../examples/coating_experiment.hpp"
#include <iostream>
using namespace sift::plasma;
using namespace sift::plasma::examples;
using namespace sift::plasma::app;
static unsigned checks=0;
static void check(bool ok,const char* what){++checks;if(!ok)throw std::runtime_error(what);}
static std::string saved(const Session& s){std::ostringstream o;s.save(o);return o.str();}
static Session reopened(const Session& s){std::istringstream in(saved(s));bool legacy=true;auto out=Session::load(in,legacy);check(!legacy,"native format");return out;}
static bool has(const std::string& text,const char* part){return text.find(part)!=std::string::npos;}
int main(){
    try {
        for(unsigned w=3;w<=9;++w)for(unsigned d=2;d<=5;++d)for(unsigned e=2;e<=5;++e)for(bool open:{false,true}){
            GalleryBay bay{w,d,e,open};
            GalleryDrawing l{bay,{9,5,5,!open}},r{{3,2,2,!open},bay};
            check(recognizeGallery(layerGallery(l))==l,"left parameter roundtrip");
            check(recognizeGallery(layerGallery(r))==r,"right parameter roundtrip");
        }
        for(bool left:{false,true})for(bool right:{false,true}){
            GalleryDrawing d{{4,3,5,left},{8,5,2,right}};
            auto s=layerGallery(d);s.specimen="Renamed edited example";
            check(recognizeGallery(s)==d,"recognition independent of title");
            auto t=experimentTemplate(s);
            check(t&&t->family==ExperimentFamily::LayerGallery,"card family");
            check(t->sealed==(!left&&!right),"sealed flag from actual cap state");
            const char* msg=left?(right?"both bays open":"left bay open, right bay capped"):(right?"left bay capped, right bay open":"both bays capped");
            check(has(t->comparison,msg),"cap-aware text");
            auto changed=s;changed.cells[31*72+32]=Material::GaN;
            check(!recognizeGallery(changed)&&!experimentTemplate(changed),"reject changed control geometry");
            changed=s;changed.cells[11*72+18]=left?Material::Mask:Material::Empty;
            check(!recognizeGallery(changed),"reject partial cap");
            changed=s;changed.cells[30*72+5]=Material::InP;
            check(!recognizeGallery(changed),"reject extra material");
            changed=s;changed.damage.assign(s.cells.size(),0);
            check(!recognizeGallery(changed),"reject unsupported severity plane");
        }
        Session fresh;
        GalleryDrawing drawing{{4,3,5,true},{8,5,2,false}};
        check(fresh.authorGallery(drawing),"author gallery");
        CardPlan plan;
        auto t=experimentTemplate(fresh.lab().reference());check(bool(t),"actual session recognized");
        auto before=saved(fresh);
        check(has(experimentCardText(fresh,plan),"left bay open, right bay capped"),"native card text");
        check(experimentStage(fresh,t->suggested)==ExperimentStage::ObserveRemoval,"initial stage");
        auto obs=observeCoating(fresh);check(obs&&obs->history==CoatingHistory::None&&obs->regions.size()==3,"blank observation");
        check(saved(fresh)==before,"all inspection is read-only");
        check(fresh.select(Mode::ReferenceDeposit),"select coating");
        for(int i=0;i<8;++i)fresh.step();
        before=saved(fresh);
        obs=observeCoating(fresh);
        check(obs&&obs->history==CoatingHistory::RayFilm&&obs->rayEntries>0&&obs->acceptedFilm>0,"actual canonical film history");
        check(obs->regions.size()==3,"three actual windows");
        auto& ref=fresh.lab().reference();auto& end=fresh.lab().section();
        unsigned capped=0,enclosed=0,openFilm=0;
        for(int y=12;y<22;++y)for(int x=46;x<62;++x)if(ref.at(x,y)==Material::Empty){++capped;check(end.at(x,y)==Material::Empty,"capped interior unchanged");}
        for(int y=31;y<35;++y)for(int x=32;x<40;++x){++enclosed;check(end.at(x,y)==Material::Empty,"enclosed interior unchanged");}
        for(int y=12;y<20;++y)for(int x=14;x<22;++x)if(ref.at(x,y)==Material::Empty&&end.at(x,y)==Material::Film)++openFilm;
        check(capped>0&&enclosed==32&&openFilm>0,"independent access contrasts");
        check(saved(fresh)==before,"observation did not mutate history");
        auto copy=reopened(fresh);check(saved(copy)==before,"exact saved coating state");
        check(recognizeGallery(copy.lab().reference())==drawing,"reopened edited gallery");
        check(experimentCardText(copy,plan)==experimentCardText(fresh,plan),"persisted card text");
        check(observeCoating(copy)->acceptedFilm==obs->acceptedFilm,"persisted film observation");
        Session staged;check(staged.authorGallery(drawing),"staged gallery");
        for(int i=0;i<5;++i)staged.step();
        check(staged.lab().ledger().acceptedEtch>0,"real removal");
        check(experimentStage(staged,t->suggested)==ExperimentStage::Bookmark,"after removal stage");
        check(staged.captureAfterEtch(),"manual checkpoint");
        check(experimentStage(staged,t->suggested)==ExperimentStage::ChooseCoating,"after checkpoint stage");
        check(staged.select(Mode::ReferenceDeposit),"manual coating choice");
        check(experimentStage(staged,t->suggested)==ExperimentStage::ObserveCoverage,"selection not execution");
        staged.step();
        check(experimentStage(staged,t->suggested)==ExperimentStage::ReviewExisting,"executed workflow stage");
        before=saved(staged);auto card=experimentCardText(staged,plan);
        check(has(card,"removal turns 5; film turns 1")&&has(card,"Frozen checkpoint: step 5"),"honest actual workflow card");
        check(!observeCoating(staged),"not misclassified as coating-only");
        check(saved(staged)==before,"staged card read-only");
        copy=reopened(staged);check(saved(copy)==before&&experimentCardText(copy,plan)==card,"staged save/reopen");
        std::cout<<"Virtual authored gallery observation PASS: "<<checks<<" checks; open pocket "<<openFilm<<" film cells; "<<capped<<" capped interior and "<<enclosed<<" enclosed cells unchanged\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<" at check "<<checks<<"\n";return 1;}
}

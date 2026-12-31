// SPDX-License-Identifier: GPL-3.0-only
#include "../../examples/layer_gallery.hpp"
#include "../../app/session.hpp"
#include "../grid_void_view.hpp"
#include <iostream>
#include <numeric>
#include <sstream>

using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::examples;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void check(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream out;s.save(out);return out.str();}
Session reopen(const Session& s){
    auto saved=bytes(s);std::istringstream in(saved);bool legacy=true;
    auto r=Session::load(in,legacy);check(!legacy&&bytes(r)==saved,"canonical sequence persistence");return r;
}
Session fresh(const GalleryDrawing& spec){
    auto grid=layerGallery(spec);Lab lab(grid);std::ostringstream out;lab.save(out);
    std::istringstream in(out.str());bool legacy=false;
    auto s=Session::load(in,legacy);
    check(legacy&&s.lab().reference()==grid&&s.lab().section()==grid,"existing custom reference import");
    check(s.setRegions(galleryWindows()),"authored windows");
    return s;
}
void enclosed(const Section& grid) {
    for(int y=31;y<35;++y)for(int x=32;x<40;++x)check(grid.at(x,y)==Material::Empty,"fixed enclosed witness");
}
void blocked(const Session& s) {
    check(s.sequenceProgress().state==SequenceState::Blocked&&!s.afterEtch(),"blocked prep has no invented checkpoint");
    check(s.lab().ledger().acceptedEtch==0&&s.lab().ledger().acceptedFilm==0,"blocked no accepted operation");
    check(s.lab().section()==s.lab().reference()&&s.lab().balanced(),"blocked exact geometry and ledger");
    enclosed(s.lab().section());
}
void completed(Session& s){
    check(s.sequenceProgress().state==SequenceState::Complete&&s.afterEtch()&&s.lab().balanced(),"complete canonical sequence");
    const auto& ref=s.lab().reference();const auto& etch=s.afterEtch()->section();const auto& coat=s.lab().section();
    const auto rows=s.workflow();check(rows.size()==3,"three copied gallery windows");
    Counts actualRemoved{};std::uint64_t actualFilm=0;
    for(std::size_t k=0;k<rows.size();++k){
        const auto& r=rows[k];Counts rm{},now{};std::uint64_t films=0;
        check(r.unreachableFilm==0,"no film in enclosed cells");
        for(int y=0;y<ref.height;++y)for(int x=r.window.begin;x<r.window.end;++x){
            auto a=ref.at(x,y),b=etch.at(x,y),c=coat.at(x,y);
            if(a!=b){check(b==Material::Empty&&a!=Material::Mask,"actual removal only");++rm[unsigned(a)];}
            if(b!=c){check(b==Material::Empty&&c==Material::Film,"actual film only");++films;}
            ++now[unsigned(c)];
        }
        check(r.removed==rm&&r.present==now&&r.newFilm==films,"per-window exact coordinate census");
        for(unsigned i=0;i<material_count;++i)actualRemoved[i]+=rm[i];
        actualFilm+=films;
    }
    check(actualRemoved==s.lab().ledger().removed&&actualFilm==s.lab().ledger().acceptedFilm,"full partition reconciles ledger");
    check(actualFilm>0&&s.lab().ledger().acceptedEtch>0,"actual visible change");
    enclosed(ref);enclosed(etch);enclosed(coat);
    const auto done=bytes(s);check(!s.resumeSequence(),"complete cannot resume");s.step();check(bytes(s)==done,"complete step inert");
    auto copy=reopen(s);check(copy.afterEtch()->section()==etch,"immutable checkpoint reopen");
    std::cout<<"  accepted removal "<<s.lab().ledger().acceptedEtch<<" film "<<actualFilm
             <<" | window film "<<rows[0].newFilm<<"/"<<rows[1].newFilm<<"/"<<rows[2].newFilm<<'\n';
}
}
int main(){try{
    const auto defaultGrid=layerGallery();
    auto changed=GalleryDrawing{};changed.left.halfWidth=7;changed.left.extra=2;changed.right.open=false;
    auto edited=layerGallery(changed);
    check(defaultGrid.valid()&&edited.valid()&&defaultGrid.width==edited.width&&defaultGrid.height==edited.height,"valid editable drawing");
    check(defaultGrid.cells!=edited.cells&&edited.at(54,11)==Material::Mask&&edited.at(18,11)==Material::Empty,"independent cap and extent");
    auto topology=gridVoidChanges(defaultGrid,edited,galleryWindows());
    check(topology&&topology->reference.enclosedComponents==1&&topology->current.enclosedComponents==2,
          "cap closes one independent pocket, in addition to the permanent witness");
    check(edited.at(11,12)==Material::Empty&&defaultGrid.at(11,12)!=Material::Empty,"edited extent visible");
    bool refused=false;try{auto invalid=changed;invalid.left.halfWidth=10;(void)layerGallery(invalid);}catch(const std::invalid_argument&){refused=true;}
    check(refused,"invalid drawing refused");
    const SequencePlan p{{Mode::ReferenceEtch,70,80,20},{Mode::ReferenceDeposit,70,100,20}};
    for(auto drawing:{GalleryDrawing{},changed}){
        auto s=fresh(drawing);auto before=bytes(s);
        check(s.authorSequence(p)&&bytes(s)!=before&&s.sequenceProgress().state==SequenceState::Paused,"explicit authored virtual sequence");
        check(s.resumeSequence(),"begin");
        for(unsigned i=0;i<20&&!s.afterEtch()&&s.sequenceProgress().state==SequenceState::Ready;++i)s.step();
        check(s.afterEtch()&&s.sequenceProgress().stage==1,"real frozen checkpoint");
        check(s.lab().section()==s.afterEtch()->section(),"no coating on transition");
        const auto frozen=s.afterEtch()->section();
        s.pauseSequence();auto copy=reopen(s);check(copy.resumeSequence()&&s.resumeSequence(),"exact interrupted continuation");
        for(unsigned i=0;i<20&&s.sequenceProgress().state==SequenceState::Ready;++i){s.step();copy.step();check(bytes(copy)==bytes(s),"resume exact");}
        check(s.afterEtch()->section()==frozen,"frozen endpoint unchanged");
        completed(s);
        if(!drawing.right.open){
            const auto closed=s.workflow()[2];
            check(closed.removed==Counts{},"capped right bay removal remains zero");
            for(const auto& material:closed.interfaces)for(const auto& face:material)
                check(face.exposed==0&&face.coated==0,"cap film is not exposed substrate coverage");
        }
    }
    GalleryDrawing sealed;sealed.left.open=false;sealed.right.open=false;
    auto capped=fresh(sealed);check(capped.authorSequence(p)&&capped.resumeSequence(),"sealed matched sequence");
    for(unsigned i=0;i<20&&capped.sequenceProgress().state==SequenceState::Ready;++i)capped.step();
    blocked(capped);(void)reopen(capped);
    auto dark=fresh({});auto off=p;off.preparation.source=0;check(dark.authorSequence(off),"disabled source control");
    const auto stopped=bytes(dark);dark.step();check(bytes(dark)==stopped&&dark.lab().tick()==0,"source disabled no step");blocked(dark);
    std::cout<<"Virtual layer gallery PASS "<<checks<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

// SPDX-License-Identifier: GPL-3.0-only
#include "app/fresh_picture_authoring.hpp"
#include <iostream>
using namespace sift::plasma;
using namespace sift::plasma::app;
unsigned checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
int main(){try{
    Session s;auto initial=pictureSnapshot(s);auto source=s.lab().reference();
    auto draft=FreshPictureDraft::begin(s);check(bool(draft),"begin fresh");
    auto bad=[&](auto shape,auto x,auto y,auto w,auto h,auto c,auto m,auto mirror){return !pictureStroke(shape,x,y,w,h,c,m,mirror,source);};
    check(bad("oval","0","0","2","2","3","any","single"),"shape strict");
    check(bad("rect","-1","0","2","2","3","any","single"),"signed coordinate");
    check(bad("rect","0","0","0","2","3","any","single"),"empty span");
    check(bad("rect","0","0","513","2","3","any","single"),"bounds");
    check(bad("rect","0","0","2","2","8","any","single"),"invalid color");
    check(bad("rect","0","0","2","2","3","9","single"),"invalid match");
    check(bad("rect","0","0","2","2","3","any","both"),"invalid mirror");
    auto a=pictureStroke("ellipse","2","1","7","5","3","any","mirror",source);
    auto b=pictureStroke("diamond","2","1","7","5","2","3","single",source);
    check(a&&b&&draft->add(*a)&&draft->add(*b),"stage two ordered strokes");
    auto expected=examples::previewFreshPicture(source,draft->strokes());
    check(expected&&expected->changedCoordinates>0&&draft->preview()->picture==expected->picture,"actual ordered preview");
    check(pictureSnapshot(s)==initial,"stage preview not live");
    check(!draft->accept(s,false)&&pictureSnapshot(s)==initial,"explicit confirmation");
    check(draft->canUndo()&&!draft->canRedo(),"initial history bounds");
    auto finalPreview=draft->preview()->picture;
    check(draft->undo()&&draft->strokes().size()==1&&draft->canRedo()&&draft->redoCount()==1,"undo tail");
    auto firstPreview=draft->preview()->picture;
    check(firstPreview!=finalPreview,"undo visibly changes ordered drawing");
    check(draft->undo()&&!draft->canUndo()&&draft->redoCount()==2&&draft->preview()->picture==source,"undo to source");
    check(!draft->undo(),"cannot undo past source");
    check(draft->redo()&&draft->preview()->picture==firstPreview,"redo restores first ordered stroke");
    check(draft->redo()&&draft->preview()->picture==finalPreview&&!draft->canRedo()&&!draft->redo(),"redo exact final drawing");
    check(draft->undo(),"undo for branch");
    auto invalid=*b;invalid.width=0;
    check(!draft->add(invalid)&&draft->canRedo()&&draft->preview()->picture==firstPreview,"invalid stroke keeps redo");
    check(draft->add(*b)&&!draft->canRedo()&&draft->preview()->picture==finalPreview,"new edit discards redo branch");
    check(pictureSnapshot(s)==initial,"complete edit history remains uncommitted");
    bool wasLegacy=false;std::istringstream copy(initial);Session changed=Session::load(copy,wasLegacy);check(changed.knob(0,35)&&!draft->accept(changed,true),"stale non-geometry setup rejected");
    auto stale=pictureSnapshot(changed);check(!draft->accept(changed,true)&&pictureSnapshot(changed)==stale,"stale refusal atomic");
    check(draft->accept(s,true),"fresh accepted");
    auto picture=expected->picture;picture.specimen="Fresh fictional colour picture";
    check(s.lab().reference()==picture&&s.lab().section()==picture&&s.lab().tick()==0,"same drawn bytes accepted as fresh");
    check(s.regions().size()==3&&!s.afterEtch()&&!s.sequence()&&!s.pendingSurface()&&!s.field(),"default fresh state and new regions");
    check(!draft->accept(s,true),"old source rejected");
    auto saved=pictureSnapshot(s);bool legacy=true;std::istringstream in(saved);auto re=Session::load(in,legacy);
    check(!legacy&&pictureSnapshot(re)==saved&&re.lab().reference()==picture,"exact canonical save/reopen");
    re.reset();check(re.lab().reference()==picture&&re.lab().section()==picture&&re.lab().tick()==0,"reset restores authored reference");
    auto empty=FreshPictureDraft::begin(re);check(empty&&!empty->accept(re,true),"no-op refused");
    auto full=FreshPictureDraft::begin(re);for(unsigned i=0;i<examples::maxPictureStrokes;++i)check(full->add(*a),"bounded strokes");
    check(!full->add(*a),"65th refused");
    check(full->undo()&&full->redoCount()==1&&full->redo()&&full->strokes().size()==examples::maxPictureStrokes,"redo at cap");
    check(full->undo()&&full->add(*a)&&!full->redo()&&full->strokes().size()==examples::maxPictureStrokes,"branch at cap");
    Session worked;worked.step();auto prior=pictureSnapshot(worked);
    check(!FreshPictureDraft::begin(worked)&&!worked.authorFreshPicture(worked.lab().reference(),draft->strokes())&&pictureSnapshot(worked)==prior,"worked session protected");
    Session damage;damage.sample(Sample::SiCDamaged);prior=pictureSnapshot(damage);
    check(!FreshPictureDraft::begin(damage)&&pictureSnapshot(damage)==prior,"severity plane protected");
    Session seq;check(seq.authorSequence({{Mode::ReferenceEtch,1,1,1},{Mode::ReferenceDeposit,1,1,1}}),"sequence fixture");
    prior=pictureSnapshot(seq);check(!FreshPictureDraft::begin(seq)&&pictureSnapshot(seq)==prior,"paused plan protected");
    std::cout<<"Fresh fictional picture authoring: "<<checks<<" checks passed.\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

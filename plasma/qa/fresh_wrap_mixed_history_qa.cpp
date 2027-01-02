// SPDX-License-Identifier: GPL-3.0-only
#include "app/fresh_picture_authoring.hpp"
#include <iostream>
using namespace sift::plasma;
using namespace sift::plasma::examples;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void ck(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
std::string pixels(const Section& s){
    std::string out;
    for(int y=0;y<s.height;++y){
        for(int x=0;x<s.width;++x)out+=pictureGlyph(s.at(x,y));
        out+='\n';
    }
    return out;
}
void expect(const FreshPictureDraft& d,int w,int h,std::string_view expected){
    auto p=d.preview();
    ck(p&&p->picture.width==w&&p->picture.height==h&&pixels(p->picture)==expected,"exact authored canvas coordinates");
}
}
int main()try{
    // Entirely fictional palette picture. No simulated model steps.
    Session s;const auto original=pictureSnapshot(s);
    auto d=FreshPictureDraft::begin(s);ck(bool(d),"fresh draft");
    ck(d->addClipboard({"SIFTWORKS-PICTURE 1\n3 2\nIMF\nCGA\n",0,0,MotifPaste::ReplaceAll,true}),"import fictional image");
    expect(*d,3,2,"IMF\nCGA\n");
    const auto base=d->preview()->picture;
    const PictureWrap oldRect{{0,0,3,2},1,0};
    auto oldReview=previewFreshPictureWrap(base,oldRect);ck(bool(oldReview),"review before resize");
    auto pad=previewFreshCanvas(base,{-1,-1,5,4});
    ck(pad&&d->stageCanvas(base,*pad,pad->frame,false),"explicit transparent expansion");
    expect(*d,5,4,".....\n.IMF.\n.CGA.\n.....\n");
    ck(!d->stagePictureWrap(base,*oldReview,oldRect),"old-size review refused after reframe");
    const auto expanded=d->preview()->picture;
    PictureWrap shift{{1,1,4,2},1,0};
    auto shifted=previewFreshPictureWrap(expanded,shift);
    ck(shifted&&d->stagePictureWrap(expanded,*shifted,shift),"wrap newly expanded coordinates");
    expect(*d,5,4,".....\n..IMF\n..CGA\n.....\n");
    auto afterWrap=d->preview()->picture;
    auto crop=previewFreshCanvas(afterWrap,{1,1,4,2});
    ck(crop&&crop->occupiedDiscarded==0&&d->stageCanvas(afterWrap,*crop,crop->frame,false),"crop empty frame after wrap");
    expect(*d,4,2,".IMF\n.CGA\n");
    ck(!d->stagePictureWrap(expanded,*shifted,shift),"stale expanded shape refused after crop");
    const auto cropped=d->preview()->picture;
    PictureWrap shift2{{0,0,4,2},-1,1};
    auto second=previewFreshPictureWrap(cropped,shift2);
    ck(second&&d->stagePictureWrap(cropped,*second,shift2),"wrap newly cropped coordinates");
    expect(*d,4,2,"CGA.\nIMF.\n");
    ck(d->operations().size()==5&&pictureSnapshot(s)==original,"five ordered draft operations no live mutation");
    ck(d->undo(),"undo second wrap");expect(*d,4,2,".IMF\n.CGA\n");
    ck(d->undo(),"undo crop");expect(*d,5,4,".....\n..IMF\n..CGA\n.....\n");
    ck(d->undo(),"undo first wrap");expect(*d,5,4,".....\n.IMF.\n.CGA.\n.....\n");
    ck(d->undo(),"undo expansion");expect(*d,3,2,"IMF\nCGA\n");
    ck(d->redoCount()==4&&!d->stagePictureWrap(expanded,*shifted,shift)&&d->redoCount()==4,"stale refusal preserves entire redo chain");
    ck(d->redo(),"redo expansion");expect(*d,5,4,".....\n.IMF.\n.CGA.\n.....\n");
    ck(d->redo(),"redo first wrap");expect(*d,5,4,".....\n..IMF\n..CGA\n.....\n");
    ck(d->redo(),"redo crop");expect(*d,4,2,".IMF\n.CGA\n");
    ck(d->redo(),"redo second wrap");expect(*d,4,2,"CGA.\nIMF.\n");
    ck(!d->canRedo(),"redo exhausted");
    // Cap test uses only the same tiny picture, not a repeated geometry matrix.
    const PictureWrap rotate{{0,0,4,2},1,0};
    while(d->operations().size()<maxPictureStrokes){
        const auto current=d->preview()->picture;auto review=previewFreshPictureWrap(current,rotate);
        ck(review&&review->changed&&d->stagePictureWrap(current,*review,rotate),"non-noop wrap up to capacity");
    }
    const auto full=d->preview()->picture;auto fullReview=previewFreshPictureWrap(full,rotate);
    ck(fullReview&&fullReview->changed&&!d->stagePictureWrap(full,*fullReview,rotate)&&d->preview()->picture==full,"cap refuses valid operation unchanged");
    ck(d->undo()&&d->redoCount()==1,"undo at cap");
    auto reopenedSlot=d->preview()->picture;
    ck(!d->stagePictureWrap(full,*fullReview,rotate)&&d->redoCount()==1,"stale review leaves cap redo available");
    const PictureWrap alternative{{0,0,4,2},0,1};
    auto alternativeReview=previewFreshPictureWrap(reopenedSlot,alternative);
    ck(alternativeReview&&alternativeReview->changed&&d->stagePictureWrap(reopenedSlot,*alternativeReview,alternative),"fresh alternative consumes reopened slot");
    ck(d->operations().size()==maxPictureStrokes&&!d->canRedo(),"new branch clears redo at cap");
    const auto final=d->preview()->picture;
    ck(final==alternativeReview->picture&&pictureSnapshot(s)==original,"exact final preview remains isolated");
    ck(!d->accept(s,false)&&pictureSnapshot(s)==original,"explicit confirmation protects live session");
    ck(d->accept(s,true)&&s.lab().reference().cells==final.cells&&s.lab().reference()==s.lab().section()&&s.lab().history().empty(),"fresh reference only");
    const auto bytes=pictureSnapshot(s);std::istringstream in(bytes);bool legacy=true;auto loaded=Session::load(in,legacy);
    ck(!legacy&&pictureSnapshot(loaded)==bytes,"canonical accepted picture reopen");
    loaded.reset();ck(loaded.lab().reference()==s.lab().reference()&&loaded.lab().section()==s.lab().reference(),"reset retains exact picture");
    ck(!d->accept(s,true),"old draft cannot reaccept after canonical commit");
    std::cout<<"Fictional wrap/canvas mixed history QA PASS: "<<checks<<" checks; expand, wrap, crop, wrap, cap, stale/redo branch, canonical save/reopen. Host only, not UI.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

// SPDX-License-Identifier: GPL-3.0-only
#include "../../app/fresh_picture_authoring.hpp"
#include <iostream>
#include <limits>
using namespace sift::plasma;
using namespace sift::plasma::examples;
using namespace sift::plasma::app;
namespace {
std::size_t checks=0,cases=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
int wrap(long long a,int n){long long b=a%n;return int(b<0?b+n:b);}
Section makePicture(int w,int h){
    Section s{w,h,"Fictional wrapping palette",{}};
    for(int y=0;y<h;++y)for(int x=0;x<w;++x)
        s.cells.push_back(Material((x*5+y*3+(x*y)%7)%material_count));
    return s;
}
void oracle(const Section& s,const PictureWrap& op){
    ++cases;auto p=previewFreshPictureWrap(s,op);
    check(bool(p),"valid permutation");
    check(p->picture.width==s.width&&p->picture.height==s.height&&p->picture.specimen==s.specimen,"fixed picture");
    check(p->histogram==s.count()&&p->picture.count()==s.count(),"exact occupied and empty census");
    check(p->selected==std::size_t(op.rect.width)*op.rect.height,"selection size");
    const auto r=op.rect;std::size_t changed=0;
    for(int y=0;y<s.height;++y)for(int x=0;x<s.width;++x){
        auto expected=s.at(x,y);
        if(x>=r.x&&x<r.x+r.width&&y>=r.y&&y<r.y+r.height)
            expected=s.at(r.x+wrap(static_cast<long long>(x-r.x)-op.dx,r.width),
                          r.y+wrap(static_cast<long long>(y-r.y)-op.dy,r.height));
        check(p->picture.at(x,y)==expected,"independent destination inverse oracle and untouched exterior");
        changed+=expected!=s.at(x,y);
    }
    check(p->changed==changed,"changed pixels counted");
    check(p->wrappedX==wrap(op.dx,r.width)&&p->wrappedY==wrap(op.dy,r.height),"canonical signed offset");
    auto inverse=previewFreshPictureWrap(p->picture,{r,-p->wrappedX,-p->wrappedY});
    check(inverse&&inverse->picture==s,"exact inverse");
}
}
int main()try{
    using M=Material;
    Section known{5,3,"Fictional palette",{
        M::Empty,M::InP,M::Mask,M::Film,M::SiC,
        M::GaN,M::AlGaN,M::Si,M::Empty,M::Film,
        M::Empty,M::Mask,M::GaN,M::SiC,M::InP}};
    PictureWrap op{{1,0,3,2},1,-1};
    auto p=previewFreshPictureWrap(known,op);
    check(p&&p->changed==6&&p->selected==6,"known six-pixel wrap");
    auto expected=known;expected.cells={
        M::Empty,M::Empty,M::AlGaN,M::Si,M::SiC,
        M::GaN,M::Film,M::InP,M::Mask,M::Film,
        M::Empty,M::Mask,M::GaN,M::SiC,M::InP};
    check(p->picture==expected,"known wrapped output");
    const int extremes[]={0,1,-1,7,-11,std::numeric_limits<int>::max(),std::numeric_limits<int>::min()};
    for(int w=1;w<=6;++w)for(int h=1;h<=6;++h){
        auto s=makePicture(w+2,h+2);
        for(int a:extremes)for(int b:extremes)oracle(s,{{1,1,w,h},a,b});
    }
    oracle(makePicture(512,512),{{0,0,512,512},std::numeric_limits<int>::min(),std::numeric_limits<int>::max()});
    check(!previewFreshPictureWrap(known,{{1,0,0,2},1,1}),"zero width");
    check(!previewFreshPictureWrap(known,{{-1,0,1,2},1,1}),"negative coordinate");
    check(!previewFreshPictureWrap(known,{{1,0,std::numeric_limits<int>::max(),2},1,1}),"overflow extent");
    auto damaged=known;damaged.damage.assign(15,0);
    check(!previewFreshPictureWrap(damaged,op),"non-picture metadata refused");
    check(bool(acceptFreshPictureWrap(known,known,*p,op)),"exact review accepted");
    auto stale=known;stale.cells[0]=M::Si;
    check(!acceptFreshPictureWrap(known,stale,*p,op),"stale exterior change refused");
    auto forged=*p;forged.changed++;
    check(!acceptFreshPictureWrap(known,known,forged,op),"forged evidence refused");
    forged=*p;forged.wrappedX=0;
    check(!acceptFreshPictureWrap(known,known,forged,op),"forged normalized offset refused");
    check(!acceptFreshPictureWrap(known,known,*p,{op.rect,4,-1}),"submitted exact shift changed despite equal wrap");
    Session s;const auto initial=pictureSnapshot(s);
    auto d=FreshPictureDraft::begin(s);check(bool(d),"fresh draft");
    check(d->addClipboard({*encodePictureClipboard(known),0,0,MotifPaste::ReplaceAll,true}),"stage picture");
    const auto source=d->preview()->picture;
    const auto review=previewFreshPictureWrap(source,op);
    check(review&&d->stagePictureWrap(source,*review,op),"stage one wrap stamp");
    check(d->operations().size()==2&&d->preview()->picture==review->picture&&pictureSnapshot(s)==initial,"isolated exact operation");
    check(d->undo()&&d->preview()->picture==source&&d->canRedo(),"undo");
    const PictureWrap zero{op.rect,3,2};
    auto nochange=previewFreshPictureWrap(source,zero);
    check(nochange&&!nochange->changed&&!d->stagePictureWrap(source,*nochange,zero)&&d->canRedo(),"no-op retains redo");
    check(d->redo()&&d->preview()->picture==review->picture&&!d->canRedo(),"redo");
    check(!d->stagePictureWrap(source,*review,op),"stale draft");
    check(!d->accept(s,false)&&pictureSnapshot(s)==initial,"explicit fresh acceptance");
    check(d->accept(s,true)&&s.lab().reference().cells==review->picture.cells&&s.lab().reference()==s.lab().section()&&s.lab().history().empty(),"fresh isolated reference");
    const auto saved=pictureSnapshot(s);std::istringstream ss(saved);bool legacy=true;auto reopened=Session::load(ss,legacy);
    check(!legacy&&pictureSnapshot(reopened)==saved,"canonical roundtrip");
    reopened.reset();check(reopened.lab().reference()==s.lab().reference()&&reopened.lab().section()==s.lab().reference(),"reset");
    std::cout<<"Fictional picture wrapping PASS: "<<checks<<" checks, "<<cases<<" cases, exact inverse/census, signed extrema and maximum picture, review/undo/redo/save.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

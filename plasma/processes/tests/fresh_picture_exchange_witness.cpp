// SPDX-License-Identifier: GPL-3.0-only
#include "../../app/fresh_picture_authoring.hpp"
#include <iostream>
#include <limits>
using namespace sift::plasma;
using namespace sift::plasma::examples;
using namespace sift::plasma::app;
namespace {
void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
}
int main()try{
    using M=Material;
    Section source{5,3,"Fictional palette exchange",{M::Empty,M::InP,M::Mask,M::Film,M::SiC,
      M::GaN,M::AlGaN,M::Si,M::Empty,M::Film,
      M::Empty,M::Mask,M::GaN,M::SiC,M::InP}};
    PictureExchange op{{0,0,2,2},{3,1,2,2}};
    auto p=previewFreshPictureExchange(source,op);
    check(p&&p->pairs==4&&p->changed==6,"known disjoint exchange counts");
    auto expected=source; expected.cells={M::Empty,M::Film,M::Mask,M::Film,M::SiC,
        M::SiC,M::InP,M::Si,M::Empty,M::InP,M::Empty,M::Mask,M::GaN,M::GaN,M::AlGaN};
    check(p->picture==expected&&p->picture.count()==source.count()&&p->histogram==source.count(),"known whole-picture output and exact palette census");
    auto inverse=previewFreshPictureExchange(p->picture,op);
    check(inverse&&inverse->picture==source&&inverse->changed==p->changed,"exchange is an exact involution");
    auto reversed=previewFreshPictureExchange(source,{op.b,op.a});
    check(reversed&&reversed->picture==p->picture,"operand order independent");
    auto touching=previewFreshPictureExchange(source,{{0,0,2,1},{2,0,2,1}});
    check(touching&&touching->changed==4,"edge-touch valid");
    check(!previewFreshPictureExchange(source,{{0,0,2,2},{1,1,2,2}}),"overlap refused");
    check(!previewFreshPictureExchange(source,{op.a,op.a}),"identical refused");
    check(!previewFreshPictureExchange(source,{op.a,{3,1,1,2}}),"different shapes refused");
    check(!previewFreshPictureExchange(source,{op.a,{std::numeric_limits<int>::max(),0,2,2}}),"overflow refused");
    check(!previewFreshPictureExchange(source,{op.a,{3,1,-1,2}}),"negative shape refused");
    auto damaged=source;damaged.damage.assign(15,0);check(!previewFreshPictureExchange(damaged,op),"non-picture metadata refused");
    check(bool(acceptFreshPictureExchange(source,source,*p,op)),"exact reviewed result accepted");
    auto stale=source;stale.cells[2]=M::Empty;
    check(!acceptFreshPictureExchange(source,stale,*p,op),"stale source rejected outside selection");
    auto forged=*p;forged.changed++;check(!acceptFreshPictureExchange(source,source,forged,op),"forged review refused");
    check(!acceptFreshPictureExchange(source,source,*p,{op.b,op.a}),"changed submitted request refused");
    Session s;const auto initial=pictureSnapshot(s);
    auto d=FreshPictureDraft::begin(s);check(bool(d),"fresh draft");
    check(d->addClipboard({*encodePictureClipboard(source),0,0,MotifPaste::ReplaceAll,true}),"stage example image");
    const auto before=d->preview()->picture;
    auto review=previewFreshPictureExchange(before,op);
    check(review&&d->stagePictureExchange(before,*review,op),"reviewed exchange staged");
    check(d->operations().size()==2&&d->preview()->picture==review->picture&&pictureSnapshot(s)==initial,"single operation and live isolation");
    check(d->undo()&&d->preview()->picture==before&&d->canRedo(),"undo exact");
    check(!d->stagePictureExchange(before,*review,{op.a,op.a})&&d->canRedo(),"invalid edit preserves redo");
    check(d->redo()&&d->preview()->picture==review->picture&&!d->canRedo(),"redo exact");
    check(!d->stagePictureExchange(before,*review,op),"stale draft refused");
    Section same{2,1,"Same palette",{M::Mask,M::Mask}};
    auto identical=previewFreshPictureExchange(same,{{0,0,1,1},{1,0,1,1}});
    check(identical&&!identical->changed,"same-colour exchange is no-op");
    auto flat=FreshPictureDraft::begin(s);
    check(flat&&flat->addClipboard({*encodePictureClipboard(same),0,0,MotifPaste::ReplaceAll,true}),"flat image staged");
    auto flatSource=flat->preview()->picture;
    auto noop=previewFreshPictureExchange(flatSource,identical->exchange);
    check(noop&&!flat->stagePictureExchange(flatSource,*noop,noop->exchange)&&flat->operations().size()==1,"no-op not added");
    check(!d->accept(s,false)&&pictureSnapshot(s)==initial,"explicit confirmation");
    check(d->accept(s,true)&&s.lab().reference().cells==review->picture.cells&&s.lab().reference()==s.lab().section()&&s.lab().history().empty(),"fresh reference commits with empty history");
    const auto saved=pictureSnapshot(s);std::istringstream ss(saved);bool legacy=true;auto reopened=Session::load(ss,legacy);
    check(!legacy&&pictureSnapshot(reopened)==saved,"canonical save/reopen exact");
    reopened.reset();check(reopened.lab().reference()==s.lab().reference()&&reopened.lab().section()==s.lab().reference(),"reset exact");
    std::cout<<"Fictional picture exchange PASS: disjoint 2x2 patches, 4 pairs / 6 changed pixels, exact census, involution, stale/overlap/no-op controls, one-step draft history and canonical save/reopen.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

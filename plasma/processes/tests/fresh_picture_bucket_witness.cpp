// SPDX-License-Identifier: GPL-3.0-only
#include "../../examples/fresh_picture_bucket.hpp"
#include "../../examples/layer_gallery.hpp"
#include "../../app/session.hpp"
#include <algorithm>
#include <iostream>
#include <limits>
#include <sstream>
using namespace sift::plasma;
using namespace sift::plasma::examples;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
std::string save(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Session fresh(const Section& s){Lab l(s);std::ostringstream o;l.save(o);std::istringstream in(o.str());bool legacy=false;auto out=Session::load(in,legacy);check(legacy&&out.lab().reference()==s,"fresh canonical reference");return out;}
}
int main() try {
    using M=Material;
    using B=BucketStatus;
    // Small graphic: diagonal-only adjacent Empty pixel must not be joined.
    Section s{8,7,"Palette bucket test",std::vector<Material>(56,M::Mask)};
    for(auto k:{18,19,27,35,36,45})s.cells[k]=M::Empty;
    auto base=s;
    BucketFill fill{{1,1,6,5},2,2,M::Film,true};
    auto p=previewFreshBucket(s,fill);
    auto ids=p.selected;std::sort(ids.begin(),ids.end());
    check(s==base&&p.status==B::Changed&&p.original==M::Empty,"source immutable and enclosed component selected");
    check(ids==std::vector<std::size_t>{18,19,27,35,36},"only orthogonally connected coordinates, excludes diagonal");
    for(std::size_t i=0;i<s.cells.size();++i)
        check(p.picture.cells[i]==(std::binary_search(ids.begin(),ids.end(),i)?M::Film:s.cells[i]),"exact palette fill; remainder unchanged");
    auto cap=previewFreshBucket(s,{{2,2,4,3},2,2,M::Film,true});
    check(cap.status==B::Boundary&&cap.picture==s,"touching crop edge refuses all writes");
    cap=previewFreshBucket(s,{{2,2,4,3},2,2,M::Film,false});
    check(cap.status==B::Changed&&cap.selected.size()==5,"explicit crop-boundary override");
    check(previewFreshBucket(s,{{1,1,6,5},5,5,M::Film,true}).status==B::Boundary,"isolated border singleton refused");
    auto no=fill;no.paint=M::Empty;
    check(previewFreshBucket(s,no).status==B::NoChange&&!acceptFreshBucket(s,s,no),"same-colour is no change not accept");
    check(acceptFreshBucket(s,s,fill)==std::optional<Section>{p.picture},"recomputed unchanged source acceptance");
    auto stale=s;stale.cells[0]=M::InP;
    check(!acceptFreshBucket(s,stale,fill),"whole-source stale refusal");
    auto malformed=s;malformed.cells.pop_back();
    check(previewFreshBucket(malformed,fill).status==B::Invalid,"malformed source refused");
    auto damage=s;damage.damage.assign(s.cells.size(),0);
    check(previewFreshBucket(damage,fill).status==B::Invalid,"severity drawing never stripped");
    auto bad=fill;bad.bounds.width=std::numeric_limits<int>::max();
    check(previewFreshBucket(s,bad).status==B::Invalid,"overflowing bounds refused");
    bad=fill;bad.seedX=0;
    check(previewFreshBucket(s,bad).status==B::Invalid,"seed outside selection refused");
    bad=fill;bad.paint=static_cast<Material>(255);
    check(previewFreshBucket(s,bad).status==B::Invalid,"invalid colour refused");
    Section big{512,512,"Maximum fictional drawing",std::vector<Material>(512*512,M::Empty)};
    auto bp=previewFreshBucket(big,{{0,0,512,512},200,300,M::Film,true});
    check(bp.status==B::Boundary&&bp.selected.size()==big.cells.size()&&bp.picture==big,"max open component remains untouched");
    bp=previewFreshBucket(big,{{0,0,512,512},200,300,M::Film,false});
    check(bp.status==B::Changed&&bp.selected.size()==big.cells.size()&&bp.picture.count()[unsigned(M::Film)]==big.cells.size(),"max explicit fill");
    // Real existing canonical drawing. Fill only the enclosed comparison
    // pocket with another palette colour, and refuse the open bay connected
    // to the picture's edge. These are virtual drawing actions, not processes.
    const auto g=layerGallery();
    BucketFill pocket{{0,0,g.width,g.height},33,32,M::Film,true};
    const auto pp=previewFreshBucket(g,pocket);
    check(pp.status==B::Changed&&pp.selected.size()==32,"canonical enclosed pocket exactly 32");
    BucketFill open{{0,0,g.width,g.height},18,13,M::Film,true};
    const auto op=previewFreshBucket(g,open);
    check(op.status==B::Boundary&&op.picture==g,"canonical open bay refuses accidental background fill");
    auto edited=acceptFreshBucket(g,g,pocket);check(edited.has_value(),"explicit fresh acceptance");
    auto a=fresh(*edited),control=fresh(g);
    check(a.lab().history().empty()&&a.lab().ledger()==Ledger{},"palette edit creates no simulated events");
    const auto bytes=save(a);std::istringstream in(bytes);bool legacy=true;auto reopened=Session::load(in,legacy);
    check(!legacy&&save(reopened)==bytes,"exact canonical reopen");
    a.step();reopened.step();control.step();
    check(save(a)==save(reopened)&&a.lab().balanced()&&control.lab().balanced(),"ordinary demo step exact reopened continuation and balanced");
    check(a.lab().ledger().acceptedEtch>0&&control.lab().ledger().acceptedEtch>0,"actual changed demo state in both arms");
    check(a.lab().reference()==*edited&&control.lab().reference()==g,"independent authored references kept");
    a.reset();check(a.lab().section()==*edited&&a.lab().history().empty(),"reset keeps accepted picture");
    std::cout<<"Virtual fresh picture bucket PASS "<<checks<<" checks; enclosed "<<pp.selected.size()
        <<", open control "<<op.selected.size()<<" refused.\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

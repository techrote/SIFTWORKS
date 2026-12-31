// SPDX-License-Identifier: GPL-3.0-only
#include "processes/paired_picture_view.hpp"
#include "examples/layer_gallery.hpp"
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void require(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
std::string snapshot(const app::Session& s){std::ostringstream out;s.save(out);return out.str();}
app::Session reopen(const std::string& bytes){std::istringstream in(bytes);bool legacy=false;auto out=app::Session::load(in,legacy);require(!legacy,"exact current session");return out;}
void checkNative(const app::Session& s,FeatureWindow left,FeatureWindow right,PairOrientation orientation){
    const auto before=snapshot(s);const auto rows=s.regions();
    const auto v=observePairedPicture(s,left,right,orientation);
    require(v&&v->committedEntries==s.lab().history().size()&&v->pendingSurface==(s.pendingSurface()!=nullptr),"actual committed metadata");
    const auto& ref=s.lab().reference();const auto& cur=s.lab().section();
    std::array<std::uint64_t,4> agreement{},changed{};
    for(int yy=0;yy<ref.height;++yy)for(int xx=left.begin;xx<left.end;++xx){
        const int offset=xx-left.begin,other=orientation==PairOrientation::Forward?right.begin+offset:right.end-offset-1;
        const auto a=ref.at(xx,yy),b=ref.at(other,yy),c=cur.at(xx,yy),d=cur.at(other,yy);
        unsigned cls=3;
        if(a==b&&c==d)cls=0;else if(a==b)cls=1;else if(c==d)cls=2;
        const bool l=a!=c,r=b!=d;const auto bit=unsigned(l)+2u*unsigned(r);
        ++agreement[cls];++changed[bit];
        const auto p=v->pairs[std::size_t(yy)*v->width+offset];
        require(static_cast<unsigned>(p.equality)==cls&&p.leftChanged==l&&p.rightChanged==r,"native exact coordinate witness");
    }
    require(v->equality==agreement&&v->changed==changed,"exact pair-count partitions");
    require(std::accumulate(v->equality.begin(),v->equality.end(),std::uint64_t{})==v->pairs.size(),"one class per coordinate pair");
    require(snapshot(s)==before&&rows.size()==s.regions().size(),"observation retains actual save and windows");
}
}
int main() try{
    using M=Material;
    const FeatureWindow a{0,2},b{5,7};
    // Hand-drawn color-only chart: gap is never observed.
    Section ref{7,2,"Fictional two-window chart",{
        M::InP,M::GaN,M::Empty,M::Empty,M::Empty,M::InP,M::Mask,
        M::InP,M::InP,M::Empty,M::Empty,M::Empty,M::InP,M::GaN}};
    auto cur=ref;
    cur.cells[0]=M::Film;cur.cells[5]=M::Film;cur.cells[6]=M::GaN;
    cur.cells[7]=M::Mask;cur.cells[3]=M::Film;
    const auto toy=pairedPicture(ref,cur,a,b);
    require(toy&&toy->width==2&&toy->height==2&&toy->pairs.size()==4,"paired chart dims ignore gap");
    require(toy->equality==std::array<std::uint64_t,4>{1,1,1,1},"all four equality transitions");
    require(toy->changed==std::array<std::uint64_t,4>{1,1,1,1},"each change mask exactly once");
    require(toy->pairs[0]==PairedPixel{PairEquality::EqualBoth,true,true}&&
            toy->pairs[1]==PairedPixel{PairEquality::CurrentEqualOnly,false,true}&&
            toy->pairs[2]==PairedPixel{PairEquality::ReferenceEqualOnly,true,false}&&
            toy->pairs[3]==PairedPixel{PairEquality::DifferentBoth,false,false},"exact four-pair chart flags");
    const auto mirrored=pairedPicture(ref,cur,a,b,PairOrientation::Reflected);
    require(mirrored&&mirrored->rightColumn(0)==6&&mirrored->rightColumn(1)==5&&
            mirrored->equality==std::array<std::uint64_t,4>{1,0,0,3},"explicit reflection not best-fit");
    require(!pairedPicture(ref,cur,{0,3},{5,7})&&!pairedPicture(ref,cur,{0,3},{2,5})&&
            !pairedPicture(ref,cur,{5,7},{0,2})&&!pairedPicture(ref,cur,{-1,1},{5,7})&&
            !pairedPicture(ref,cur,{0,2},{6,8})&&!pairedPicture(ref,cur,{0,0},{5,5})&&
            !pairedPicture(ref,cur,a,b,static_cast<PairOrientation>(99)),"invalid interval, overlap, widths and orientation refused");
    auto invalid=cur;invalid.specimen="different chart";require(!pairedPicture(ref,invalid,a,b),"different reference name refused");
    invalid=cur;invalid.cells.pop_back();require(!pairedPicture(ref,invalid,a,b),"invalid picture refused");

    // Actual authored gallery: two identical same-orientation motifs, separated
    // by an unobserved centre. Deliberately capped counterpart is a contrast
    // already present in the reference, not a newly created discrepancy.
    examples::GalleryDrawing drawing;drawing.right=drawing.left;
    app::Session matched,capped;
    require(matched.authorGallery(drawing),"actual two matching authored motifs");
    drawing.right.open=false;
    require(capped.authorGallery(drawing),"actual contrasted authored motifs");
    const FeatureWindow left{9,27},right{45,63};
    auto good=observePairedPicture(matched,left,right),negative=observePairedPicture(capped,left,right);
    require(good&&good->equality[0]==good->pairs.size()&&good->changed[0]==good->pairs.size(),"identical authored motifs equal");
    require(negative&&negative->equality[3]==2u*drawing.right.halfWidth&&negative->equality[1]==0&&negative->changed[0]==negative->pairs.size(),"capped reference mismatch is pre-existing drawing difference");
    checkNative(matched,left,right,PairOrientation::Forward);
    checkNative(capped,left,right,PairOrientation::Forward);
    checkNative(matched,left,right,PairOrientation::Reflected);
    auto reflected=observePairedPicture(matched,left,right,PairOrientation::Reflected);
    require(reflected&&reflected->equality[3]>0,"asymmetric stepped picture requires correct explicit orientation");
    matched.step();const auto acted=observePairedPicture(matched,left,right);
    require(acted&&acted->committedEntries>good->committedEntries&&matched.lab().ledger().acceptedEtch>0,"actual ordinary toy action committed");
    require(acted->changed[0]<acted->pairs.size()&&acted->equality[1]>0,"committed color change introduces an actual new mismatch");
    checkNative(matched,left,right,PairOrientation::Forward);
    const auto saved=snapshot(matched);matched=reopen(saved);
    const auto restored=observePairedPicture(matched,left,right);
    require(restored&&restored->pairs==acted->pairs&&restored->equality==acted->equality&&snapshot(matched)==saved,"saved exact picture, not reconstructed from display name");

    app::Session pending;pending.sample(app::Sample::Coating);
    require(pending.select(app::Mode::ALD),"existing toy pending-cycle witness");
    const FeatureWindow pl{0,12},pr{24,36};
    const auto before=observePairedPicture(pending,pl,pr);
    pending.step();const auto proposal=observePairedPicture(pending,pl,pr);
    require(before&&proposal&&proposal->pendingSurface&&proposal->pairs==before->pairs&&proposal->equality==before->equality&&
            proposal->committedEntries==before->committedEntries,"pending view excludes uncommitted picture");
    checkNative(pending,pl,pr,PairOrientation::Forward);
    for(unsigned i=0;i<4&&pending.pendingSurface();++i)pending.step();
    const auto completed=observePairedPicture(pending,pl,pr);
    require(completed&&!completed->pendingSurface&&completed->committedEntries>before->committedEntries,"actual committed picture after existing cycle");
    checkNative(pending,pl,pr,PairOrientation::Forward);
    std::cout<<"Virtual paired picture PASS "<<checks<<" checks; identical drawing "<<good->equality[0]
      <<", capped reference differences "<<negative->equality[3]<<", reflected original differences "<<reflected->equality[3]
      <<", new committed differences "<<acted->equality[1]<<". Fictional picture registration only.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<checks<<" "<<e.what()<<'\n';return 1;}

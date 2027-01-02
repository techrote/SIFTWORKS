// SPDX-License-Identifier: GPL-3.0-only
#include "../../examples/picture_clipboard.hpp"
#include "../../examples/layer_gallery.hpp"
#include "../../app/session.hpp"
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
    Section source{4,2,"Colour drawing", {M::Empty,M::InP,M::Mask,M::Film,M::SiC,M::GaN,M::AlGaN,M::Si}};
    const auto original=source;
    const std::string expected="SIFTWORKS-PICTURE 1\n4 2\n.IMF\nCGAS\n";
    auto whole=encodePictureClipboard(source);
    check(whole&&*whole==expected,"explicit eight-colour grammar");
    auto restored=decodePictureClipboard(*whole);
    check(restored&&restored->width==4&&restored->height==2&&restored->cells==source.cells&&restored->damage.empty(),"independent exact geometry");
    check(restored->specimen!=source.specimen&&restored->specimen==pictureClipboardLabel,"metadata not disguised as original");
    check(source==original&&encodePictureClipboard(*restored)==whole,"read-only canonical roundtrip");
    auto cropped=encodePictureClipboard(source,{1,0,2,2});
    check(cropped&&*cropped=="SIFTWORKS-PICTURE 1\n2 2\nIM\nGA\n","exact crop");
    auto noFinal=expected.substr(0,expected.size()-1);
    check(decodePictureClipboard(noFinal)==restored,"optional final newline");
    std::string crlf;for(char c:expected){if(c=='\n')crlf+='\r';crlf+=c;}
    check(decodePictureClipboard(crlf)==restored,"Windows clipboard newline");
    for(const auto& bad:std::vector<std::string>{
        "", "SIFTWORKS-PICTURE 2\n4 2\n.IMF\nCGAS\n",
        "SIFTWORKS-PICTURE 1\n04 2\n.IMF\nCGAS\n",
        "SIFTWORKS-PICTURE 1\n4 0\n.IMF\n",
        "SIFTWORKS-PICTURE 1\n513 2\n.IMF\nCGAS\n",
        "SIFTWORKS-PICTURE 1\n999999999999999999999999 2\n.IMF\nCGAS\n",
        "SIFTWORKS-PICTURE 1\n4  2\n.IMF\nCGAS\n",
        "SIFTWORKS-PICTURE 1\n4 2\n.IMF\nCGA\n",
        "SIFTWORKS-PICTURE 1\n4 2\n.IMF\nCGASX\n",
        "SIFTWORKS-PICTURE 1\n4 2\n.IMF\nCG?S\n",
        "SIFTWORKS-PICTURE 1\n4 2\n.IMF\n",
        "SIFTWORKS-PICTURE 1\n4 2\n.IMF\nCGAS\r",
        expected+"\n",expected+"operation=bad\n",std::string(pictureClipboardMaxBytes+1,'X')})
        check(!decodePictureClipboard(bad),"malformed clipboard refused");
    auto embedded=expected;embedded[embedded.find("CGAS")]='\0';
    check(!decodePictureClipboard(embedded),"embedded NUL refused");
    auto severity=source;severity.damage.assign(source.cells.size(),0);
    check(!encodePictureClipboard(severity),"aligned severity not dropped");
    check(!encodePictureClipboard(source,{0,0,std::numeric_limits<int>::max(),1}),"extreme crop refused");
    auto malformed=source;malformed.cells.pop_back();check(!encodePictureClipboard(malformed),"invalid source refused");

    Section dest{6,4,"Independent blank",std::vector<Material>(24,M::Empty)};
    dest.cells[1*6+1]=M::Si;dest.cells[2*6+2]=M::Mask;
    const auto immutable=dest;
    auto p=previewPictureClipboardPaste(dest,expected,1,1,MotifPaste::ReplaceAll);
    check(p&&p->considered==8&&p->changed==8&&p->unchanged==0&&p->skipped==0,"replace exact census");
    check(p->picture.at(1,1)==M::Empty&&p->picture.at(2,2)==M::GaN,"replace clears then overwrites");
    for(int y=0;y<dest.height;++y)for(int x=0;x<dest.width;++x)
        if(x<1||x>=5||y<1||y>=3)check(p->picture.at(x,y)==dest.at(x,y),"outside stamp unchanged");
    auto transparent=previewPictureClipboardPaste(dest,expected,1,1,MotifPaste::SkipEmptySource);
    check(transparent&&transparent->skipped==1&&transparent->changed==7&&transparent->picture.at(1,1)==M::Si,"transparent source");
    auto protect=previewPictureClipboardPaste(dest,expected,1,1,MotifPaste::EmptyDestinationOnly);
    check(protect&&protect->skipped==2&&protect->changed==6&&protect->picture.at(2,2)==M::Mask,"occupied destination protected");
    check(dest==immutable,"never mutates destination");
    check(!previewPictureClipboardPaste(dest,expected,3,1,MotifPaste::ReplaceAll),"clipping refused");
    check(!previewPictureClipboardPaste(dest,expected,1,1,static_cast<MotifPaste>(9)),"invalid paste rule");
    auto stale=dest;stale.cells[0]=M::Film;
    check(!acceptPictureClipboardPaste(dest,stale,expected,expected,1,1,MotifPaste::ReplaceAll),"stale destination refused");
    check(!acceptPictureClipboardPaste(dest,dest,expected,noFinal,1,1,MotifPaste::ReplaceAll),"stale reviewed text refused");
    check(acceptPictureClipboardPaste(dest,dest,expected,expected,1,1,MotifPaste::ReplaceAll)->picture==p->picture,"exact reviewed transaction");

    Section maximum{512,512,"Maximum virtual drawing",std::vector<Material>(512u*512u,M::Empty)};
    maximum.cells.back()=M::Si;
    auto large=encodePictureClipboard(maximum);
    check(large&&large->size()<=pictureClipboardMaxBytes,"bounded exact maximum encoding");
    auto largeRestored=decodePictureClipboard(*large);
    check(largeRestored&&largeRestored->cells==maximum.cells,"maximum exact colour restoration");

    // Existing canonical toy gallery exported/imported as a new drawing. Its
    // geometry is identical, but there is no imported operation/ledger state.
    auto gallery=layerGallery();
    const auto transferable=encodePictureClipboard(gallery);
    check(transferable.has_value(),"canonical gallery can be transferred");
    auto imported=decodePictureClipboard(*transferable);
    check(imported&&imported->cells==gallery.cells&&imported->width==gallery.width&&imported->height==gallery.height,"exact gallery picture");
    auto s=fresh(*imported);auto baseline=fresh(gallery);
    check(s.lab().tick()==0&&s.lab().history().empty()&&!s.sequence()&&s.lab().ledger()==Ledger{},"no invented activity");
    auto before=save(s);std::istringstream in(before);bool legacy=true;auto reopened=Session::load(in,legacy);
    check(!legacy&&save(reopened)==before,"fresh canonical save/reopen");
    auto d=s.step();reopened.step();auto b=baseline.step();
    check(d.emitted>0&&d.etched>0,"ordinary toy action performs real work");
    check(d.etched==b.etched&&d.deposited==b.deposited&&d.emitted==b.emitted&&s.lab().section().cells==baseline.lab().section().cells,"name-only import does not alter ordinary toy action");
    check(save(s)==save(reopened)&&s.lab().balanced()&&baseline.lab().balanced(),"deterministic continuation and conserved ledger");
    s.reset();check(s.lab().section()==*imported&&s.lab().history().empty(),"reset to imported picture");
    std::cout<<"Virtual picture clipboard PASS "<<checks<<" checks, imported "<<imported->cells.size()<<" palette cells, ordinary accepted "<<d.etched<<", emitted "<<d.emitted<<".\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

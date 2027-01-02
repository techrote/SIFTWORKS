// SPDX-License-Identifier: GPL-3.0-only
#include "processes/picture_motif_search.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void check(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}
std::string bytes(const app::Session& s){std::ostringstream o;s.save(o);return o.str();}
void oracle(const Section& a,const Section& b,MotifBox t,MotifBox r){
    auto got=searchPictureMotif(a,b,t,r);check(bool(got),"valid search");
    std::vector<Material> pattern;
    for(int y=t.top;y<t.bottom;++y)for(int x=t.left;x<t.right;++x)pattern.push_back(a.cells[y*a.width+x]);
    std::vector<MotifOrigin> expected;
    std::array<std::uint64_t,4> count{};
    int w=t.right-t.left,h=t.bottom-t.top;
    for(int y=r.top;y+h<=r.bottom;++y)for(int x=r.left;x+w<=r.right;++x){
        auto extract=[&](const Section& s){std::vector<Material> v;
            for(int yy=y;yy<y+h;++yy)for(int xx=x;xx<x+w;++xx)v.push_back(s.cells[yy*s.width+xx]);
            return v;};
        auto k=unsigned(extract(a)==pattern)+2*unsigned(extract(b)==pattern);
        ++count[k];if(k)expected.push_back({x,y,MotifStatus(k)});
    }
    check(got->counts==count&&got->matches==expected,"exact independent extracted-cell oracle");
}
}
int main(){try{
    Section a{5,2,"Fictional toy",std::vector<Material>(10,Material::Empty)},b=a;
    a.cells[0]=a.cells[1]=a.cells[2]=Material::GaN; b=a;
    b.cells[1]=Material::Mask;b.cells[3]=b.cells[4]=Material::GaN;
    auto hand=searchPictureMotif(a,b,{0,0,2,1},{0,0,5,1});
    check(hand&&hand->counts==std::array<std::uint64_t,4>{0,2,2,0},"overlap, lost and gained fixture");
    oracle(a,b,{0,0,2,1},{0,0,5,2});
    auto bad=b;bad.specimen="other";check(!searchPictureMotif(a,bad,{0,0,1,1},{0,0,5,2}),"different specimen refused");
    bad=b;bad.cells.pop_back();check(!searchPictureMotif(a,bad,{0,0,1,1},{0,0,5,2}),"invalid picture refused");
    check(!searchPictureMotif(a,b,{-1,0,1,1},{0,0,5,2}),"negative box refused");
    check(!searchPictureMotif(a,b,{0,0,2,1},{0,0,1,1}),"non-fitting tile refused");
    check(!searchPictureMotif(a,b,{0,0,0,1},{0,0,5,2}),"empty tile refused");
    Section huge{512,512,"Fictional budget",std::vector<Material>(512*512,Material::Empty)};
    check(huge.valid()&&!searchPictureMotif(huge,huge,{0,0,64,64},{0,0,512,512}),"work limit rejects without partial result");
    Section small{3,2,"Toy masks",std::vector<Material>(6,Material::Empty)};
    for(unsigned i=0;i<64;++i)for(unsigned j=0;j<64;++j){
        auto x=small,y=small;
        for(unsigned k=0;k<6;++k){if(i&(1u<<k))x.cells[k]=Material::Mask;if(j&(1u<<k))y.cells[k]=Material::Mask;}
        oracle(x,y,{0,0,2,1},{0,0,3,2});
        oracle(x,y,{1,0,3,2},{0,0,3,2});
    }
    app::Session s;check(s.authorGallery({}),"fresh gallery");
    for(int i=0;i<4;++i)s.step();
    auto saved=bytes(s);
    const auto& ref=s.lab().reference();
    MotifBox tile{14,11,19,13},search{0,0,ref.width,ref.height};
    auto actual=observePictureMotif(s,tile,search);
    check(actual&&actual->committedEntries==s.lab().history().size()&&bytes(s)==saved,"actual read-only session");
    oracle(ref,s.lab().section(),tile,search);
    std::istringstream is(saved);bool legacy=true;auto reopened=app::Session::load(is,legacy);
    check(!legacy&&observePictureMotif(reopened,tile,search)==actual,"save/reopen exact");
    check(actual->counts[1]+actual->counts[3]>0,"selected original tile found");
    check(actual->counts[2]>0,"actual committed newly matching origin");
    bool found=false;
    for(int y=0;y<ref.height&&!found;++y)for(int x=0;x<ref.width&&!found;++x){
        if(ref.at(x,y)==s.lab().section().at(x,y))continue;
        MotifBox one{x,y,x+1,y+1};
        auto lost=observePictureMotif(s,one,one);
        check(lost&&lost->counts[1]==1&&lost->matches==std::vector<MotifOrigin>{{x,y,MotifStatus::ReferenceOnly}},
            "actual modified tile loses original match");
        found=true;
    }
    check(found,"actual changed picture");
    app::Session coating;coating.sample(app::Sample::Coating);
    check(coating.select(app::Mode::ALD),"existing toy coating demonstration");
    auto width=coating.lab().section().width,height=coating.lab().section().height;
    MotifBox unit{0,0,1,1},whole{0,0,width,height};
    for(int i=0;i<4;++i)coating.step();
    auto prior=observePictureMotif(coating,unit,whole);
    coating.step();
    auto pending=observePictureMotif(coating,unit,whole);
    check(prior&&pending&&pending->pendingSurface&&prior->counts==pending->counts&&prior->matches==pending->matches,
        "pending proposal excluded from committed motif census");
    std::cout<<"Virtual picture motif search PASS "<<checks<<" checks; actual matches "
        <<actual->counts[1]<<" lost, "<<actual->counts[2]<<" gained, "<<actual->counts[3]<<" both\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}


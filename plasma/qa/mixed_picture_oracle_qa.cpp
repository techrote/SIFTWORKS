// SPDX-License-Identifier: GPL-3.0-only
// Independent deterministic differential QA for a fictional integer palette drawing.
// No physical interpretation or equipment controls.
#include "app/session.hpp"
#include "app/picture_operations.hpp"
#include <algorithm>
#include <iostream>
#include <random>
#include <numeric>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::examples;
namespace {
unsigned checks=0;
void require(bool condition,const char* why) {
    ++checks; if(!condition) throw std::runtime_error(why);
}
std::string save(const Session& s) { std::ostringstream out;s.save(out);return out.str(); }
Session fresh(const Section& p) {
    std::ostringstream bytes;Lab(p).save(bytes);
    std::istringstream in(bytes.str());bool wasLegacy=false;
    auto s=Session::load(in,wasLegacy);
    require(wasLegacy&&s.lab().reference()==p,"fresh input identity");
    return s;
}
Counts census(const Section& p) {
    Counts result{};for(auto m:p.cells)++result.at(static_cast<unsigned>(m));return result;
}
std::size_t offset(const Section& p,int x,int y){return std::size_t(y*p.width+x);}
bool contains(const PictureStroke& s,int x,int y) {
    if(x<s.x||x>=s.x+s.width||y<s.y||y>=s.y+s.height)return false;
    if(s.shape==StencilShape::Rectangle)return true;
    // Evaluate normalized pixel-center geometry rather than production integer products.
    const long double u=(2.L*(x-s.x)+1)/s.width-1;
    const long double v=(2.L*(y-s.y)+1)/s.height-1;
    if(s.shape==StencilShape::Ellipse)return u*u+v*v<=1+1e-15L;
    return std::abs(u)+std::abs(v)<=1+1e-15L;
}
std::optional<StrokeCensus> oracle(Section& p,const PictureOperation& op) {
    StrokeCensus r{};
    if(auto s=std::get_if<PictureStroke>(&op)){
        for(int y=0;y<p.height;y++)for(int x=0;x<p.width;x++){
            if(!(contains(*s,x,y)||(s->mirror&&contains(*s,p.width-1-x,y))))continue;
            ++r.footprint;auto& m=p.cells[offset(p,x,y)];
            if(s->match&&m!=*s->match)continue;
            ++r.matched;if(m!=s->paint){m=s->paint;++r.changed;}
        }
    }else{
        auto b=std::get<BucketFill>(op);auto rect=b.bounds;
        auto ix=[&](int x,int y){return offset(p,x,y);};
        Material target=p.cells[ix(b.seedX,b.seedY)];
        // Fixed-point whole-rectangle connectivity, not production queue traversal.
        std::vector<bool> set(p.cells.size());set[ix(b.seedX,b.seedY)]=true;
        bool grew=true;
        while(grew){grew=false;for(int y=rect.y;y<rect.y+rect.height;y++)for(int x=rect.x;x<rect.x+rect.width;x++){
            auto k=ix(x,y);if(set[k]||p.cells[k]!=target)continue;
            if((x>rect.x&&set[ix(x-1,y)])||(x+1<rect.x+rect.width&&set[ix(x+1,y)])||
               (y>rect.y&&set[ix(x,y-1)])||(y+1<rect.y+rect.height&&set[ix(x,y+1)])){
                set[k]=true;grew=true;
            }
        }}
        if(b.paint==target)return {};
        if(b.enclosedOnly)for(int y=rect.y;y<rect.y+rect.height;y++)for(int x=rect.x;x<rect.x+rect.width;x++)
            if((x==rect.x||x==rect.x+rect.width-1||y==rect.y||y==rect.y+rect.height-1)&&set[ix(x,y)])return {};
        for(std::size_t i=0;i<set.size();++i)if(set[i]){p.cells[i]=b.paint;++r.changed;}
        r.matched=r.footprint=r.changed;
    }
    return r;
}
}
int main() try {
    std::mt19937 rng(0xc0ffeeu);
    auto pick=[&](unsigned n){return rng()%n;};
    unsigned accepted=0, refused=0, mixed=0, noChange=0;
    for(int trial=0;trial<160;++trial){
        int w=7+pick(7),h=5+pick(7);
        Section original{w,h,"Fictional QA palette",std::vector<Material>(w*h,Material::Empty)};
        for(auto& m:original.cells)m=static_cast<Material>(pick(4));
        Section independent=original;std::vector<PictureOperation> ops;
        std::vector<StrokeCensus> expected;bool valid=true;
        for(int j=0;j<12;++j){
            if(j%3==1){
                int x=pick(w),y=pick(h);
                auto old=independent.at(x,y);auto colour=static_cast<Material>((unsigned(old)+1+pick(7))%8);
                ops.emplace_back(BucketFill{{0,0,w,h},x,y,colour,(trial+j)%11==0});
            } else {
                int x=pick(w),y=pick(h);
                auto paint=static_cast<Material>(pick(8));std::optional<Material> filter;
                if(j%4==0)filter=static_cast<Material>(pick(8));
                ops.emplace_back(PictureStroke{x,y,1+int(pick(w-x)),1+int(pick(h-y)),
                    static_cast<StencilShape>(pick(3)),paint,filter,(j%2)==0});
            }
            auto r=oracle(independent,ops.back());
            if(!r){ valid=false;break;}expected.push_back(*r);
        }
        auto p=previewPictureOperations(original,ops);
        require(bool(p)==valid,"ordered rejection differential");
        auto s=fresh(original);const auto before=save(s);
        if(!valid){
            ++refused;
            require(!s.authorFreshPicture(original,ops)&&save(s)==before,"invalid suffix atomicity");
            continue;
        }
        ++mixed;
        require(p->picture==independent&&p->before==census(original)&&p->after==census(independent),"independent geometry/census");
        require(p->strokes.size()==expected.size(),"per-operation census size");
        for(std::size_t i=0;i<expected.size();i++){
            auto a=p->strokes[i],b=expected[i];
            require(a.footprint==b.footprint&&a.matched==b.matched&&a.changed==b.changed,"per-operation census");
        }
        auto net=std::inner_product(original.cells.begin(),original.cells.end(),independent.cells.begin(),std::size_t(0),
           std::plus<>{},std::not_equal_to<>{});
        require(p->changedCoordinates==net&&save(s)==before,"net changes and preview purity");
        auto stale=original;stale.cells[0]=static_cast<Material>((unsigned(stale.cells[0])+1)%8);
        require(!s.authorFreshPicture(stale,ops)&&save(s)==before,"stale first colour atomicity");
        auto invalidOps=ops;invalidOps.emplace_back(PictureStroke{-1,0,1,1});
        require(!s.authorFreshPicture(original,invalidOps)&&save(s)==before,"valid prefix malformed suffix atomicity");
        require(s.authorFreshPicture(original,ops)==(net>0),"canonical acceptance iff changed");
        if(!net){++noChange;require(save(s)==before,"net-zero save unchanged");continue;}
        ++accepted;
        require(s.lab().reference().cells==independent.cells&&s.lab().section()==s.lab().reference(),"accepted exact independent reference");
        require(s.lab().tick()==0&&s.lab().history().empty()&&s.lab().ledger()==Ledger{},"no invented activity");
        // Reopen the accepted canonical state, then verify identical ordinary toy continuation.
        const auto canonical=save(s);std::istringstream in(canonical);bool legacy=true;
        auto reopened=Session::load(in,legacy);
        require(!legacy&&save(reopened)==canonical,"exact canonical reopened bytes");
        s.step();reopened.step();
        require(save(s)==save(reopened)&&s.lab().balanced(),"deterministic ordinary continuation");
        const auto worked=save(s);
        const auto currentReference=s.lab().reference();
        const std::vector<PictureOperation> workedEdit{PictureStroke{0,0,1,1,StencilShape::Rectangle,static_cast<Material>((unsigned(currentReference.cells[0])+1)%8),{},false}};
        require(!s.authorFreshPicture(currentReference,workedEdit)&&save(s)==worked,"worked state refuses valid current-source edit");
    }
    Section p{3,3,"Reversal",std::vector<Material>(9,Material::Empty)};
    auto s=fresh(p);auto initial=save(s);
    const PictureStroke a{1,1,1,1,StencilShape::Rectangle,Material::Mask,{},false};
    const PictureStroke b{1,1,1,1,StencilShape::Rectangle,Material::Empty,{},false};
    const std::vector<PictureOperation> reverse{a,b};
    auto draft=previewPictureOperations(p,reverse);
    require(draft&&draft->changedCoordinates==0&&draft->strokes[0].changed==1&&draft->strokes[1].changed==1,"explicit write cancellation");
    require(!s.authorFreshPicture(p,reverse)&&save(s)==initial,"canonical net-zero refused");
    require(accepted>30&&refused>0&&mixed>30,"coverage floors");
    std::cout<<"Independent fictional mixed picture oracle PASS "<<checks<<" checks; "<<accepted<<" accepted, "<<refused<<" invalid sequences, "<<mixed<<" full mixed previews, "<<noChange<<" random net-zero. Explicit reversal refused.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}

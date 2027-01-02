// SPDX-License-Identifier: GPL-3.0-only
#include "../film_patch_overlap.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <numeric>

using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void chk(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
Section blank(int w,int h){return {w,h,"Toy palette picture",std::vector<Material>(std::size_t(w)*h,Material::Empty)};}
void f(Section& s,int x,int y){s.cells[std::size_t(y)*s.width+x]=Material::Film;}
std::string bytes(const Session& s){std::ostringstream out;s.save(out);return out.str();}
// Independent connected-component labels by union/min-root, not the production
// flood fill. Labels are compact IDs in first-coordinate order.
std::vector<std::size_t> ids(const Section& s){
    std::vector<std::size_t> p(s.cells.size());
    std::iota(p.begin(),p.end(),0);
    auto find=[&](std::size_t x){while(x!=p[x])x=p[x];return x;};
    auto join=[&](std::size_t x,std::size_t y){
        const auto a=find(x),b=find(y);p[std::max(a,b)]=std::min(a,b);
    };
    for(int y=0;y<s.height;++y)for(int x=0;x<s.width;++x){
        auto i=std::size_t(y)*s.width+x;
        if(s.cells[i]!=Material::Film)continue;
        if(x&&s.cells[i-1]==Material::Film)join(i,i-1);
        if(y&&s.cells[i-s.width]==Material::Film)join(i,i-s.width);
    }
    std::vector<std::size_t> out(p.size()),roots(p.size());std::size_t next=0;
    for(std::size_t i=0;i<p.size();++i)if(s.cells[i]==Material::Film){
        const auto k=find(i);if(!roots[k])roots[k]=++next;out[i]=roots[k];
    }
    return out;
}
// Direct dense coordinate census and all-pairs reconstruction. Used only on
// tiny fixtures and modest deterministic toy Session snapshots.
void oracle(const Section& a,const Section& b,const FilmOverlapView& v,
            const std::vector<FeatureWindow>& w){
    auto x=ids(a),y=ids(b);
    const auto na=*std::max_element(x.begin(),x.end()),nb=*std::max_element(y.begin(),y.end());
    chk(v.width==a.width&&v.height==a.height&&v.before.size()==na&&v.after.size()==nb,"oracle dimensions/nodes");
    std::vector<std::uint64_t> ac(na+1),bc(nb+1);
    std::vector<std::uint64_t> matrix((na+1)*(nb+1));
    for(std::size_t i=0;i<x.size();++i){++ac[x[i]];++bc[y[i]];++matrix[x[i]*(nb+1)+y[i]];}
    auto links=[&](const auto& m){
        std::vector<FilmOverlapLink> r;
        for(std::size_t j=1;j<=na;++j)for(std::size_t k=1;k<=nb;++k)
            if(const auto n=m[j*(nb+1)+k])r.push_back({j,k,n});
        return r;
    };
    auto count=[&](const auto& m){
        FilmOverlapCounts c{};
        for(std::size_t j=0;j<=na;++j)for(std::size_t k=0;k<=nb;++k){
            const auto n=m[j*(nb+1)+k];
            if(j&&k)c.shared+=n;
            else if(j)c.beforeOnly+=n;
            else if(k)c.afterOnly+=n;
        }
        return c;
    };
    chk(v.links==links(matrix)&&v.counts==count(matrix),"oracle exact links and global counts");
    for(std::size_t j=1;j<=na;++j){
        FilmOverlapNode n{j,ac[j]};
        for(std::size_t k=1;k<=nb;++k){const auto c=matrix[j*(nb+1)+k];n.shared+=c;n.peers+=bool(c);}
        chk(v.before[j-1]==n,"oracle before node");
    }
    for(std::size_t k=1;k<=nb;++k){
        FilmOverlapNode n{k,bc[k]};
        for(std::size_t j=1;j<=na;++j){const auto c=matrix[j*(nb+1)+k];n.shared+=c;n.peers+=bool(c);}
        chk(v.after[k-1]==n,"oracle after node");
    }
    chk(v.regions.size()==w.size(),"region count");
    for(std::size_t r=0;r<w.size();++r){
        std::vector<std::uint64_t> local(matrix.size());
        for(int yy=0;yy<a.height;++yy)for(int xx=w[r].begin;xx<w[r].end;++xx){
            const auto i=std::size_t(yy)*a.width+xx;++local[x[i]*(nb+1)+y[i]];
        }
        chk(v.regions[r].window.begin==w[r].begin&&v.regions[r].window.end==w[r].end&&
            v.regions[r].links==links(local)&&v.regions[r].counts==count(local),"oracle exact region clipping");
    }
}
void reversal(const FilmOverlapView& a,const FilmOverlapView& b){
    chk(a.before==b.after&&a.after==b.before&&
        a.counts.shared==b.counts.shared&&a.counts.beforeOnly==b.counts.afterOnly&&
        a.counts.afterOnly==b.counts.beforeOnly,"reverse node/census");
    auto reverse=[](const auto& links){
        std::vector<FilmOverlapLink> out;
        for(auto l:links)out.push_back({l.after,l.before,l.cells});
        std::sort(out.begin(),out.end(),[](auto x,auto y){return std::pair{x.before,x.after}<std::pair{y.before,y.after};});
        return out;
    };
    chk(reverse(a.links)==b.links,"reverse links");
    for(std::size_t i=0;i<a.regions.size();++i){
        const auto& x=a.regions[i];const auto& y=b.regions[i];
        chk(reverse(x.links)==y.links&&x.counts.shared==y.counts.shared&&
           x.counts.beforeOnly==y.counts.afterOnly&&x.counts.afterOnly==y.counts.beforeOnly,"reverse region");
    }
}
}
int main(){try{
    auto a=blank(15,7),b=a;
    // Explicit split-style, merge-style, disappearing/appearing, crossed
    // many-to-many and unchanged-patch pictures. Not inferred temporal events.
    for(int x=0;x<=2;++x)f(a,x,0);
    f(b,0,0);f(b,2,0);
    f(a,5,0);f(a,7,0);for(int x=5;x<=7;++x)f(b,x,0);
    f(a,10,0);f(b,11,2);
    for(int x=0;x<=3;++x){f(a,x,4);f(a,x,6);}
    for(int y=4;y<=6;++y){f(b,0,y);f(b,3,y);}
    f(a,8,5);f(b,8,5);
    const std::vector<FeatureWindow> gaps{{0,1},{3,4},{5,15}};
    auto r=filmPatchOverlap(a,b,gaps);chk(bool(r),"hand fixture");
    chk(r->before.size()==7&&r->after.size()==7,"hand node totals");
    chk(r->counts==FilmOverlapCounts{6,9,4},"hand common/exclusive counts");
    chk(r->links==std::vector<FilmOverlapLink>{{1,1,1},{1,2,1},{2,3,1},{3,3,1},
        {5,5,1},{5,6,1},{6,7,1},{7,5,1},{7,6,1}},"hand exact overlap links");
    chk(r->before[0].peers==2&&r->after[2].peers==2&&r->before[3].peers==0&&
        r->after[3].peers==0&&r->before[4].peers==2&&r->after[4].peers==2,"hand degree patterns");
    oracle(a,b,*r,gaps);
    auto back=filmPatchOverlap(b,a,gaps);chk(bool(back),"reverse hand");reversal(*r,*back);
    auto bad=b;bad.specimen="Other";chk(!filmPatchOverlap(a,bad,gaps),"different specimen refused");
    bad=b;bad.cells.pop_back();chk(!filmPatchOverlap(a,bad,gaps),"bad cell plane");
    chk(!filmPatchOverlap(a,b,std::vector<FeatureWindow>{{0,3},{2,6}}),"overlapping windows refused");
    chk(!filmPatchOverlap(a,b,std::vector<FeatureWindow>{}),"empty windows refused");
    chk(!filmPatchOverlap(a,b,std::vector<FeatureWindow>{{0,16}}),"outside window refused");
    chk(!filmPatchOverlap(a,b,std::vector<FeatureWindow>{{-1,1}}),"negative window refused");
    // Old per-current-patch shared totals cannot distinguish one overlapping
    // before component from two. The new graph retains that distinction.
    auto one=blank(5,2),two=one,merged=one;
    f(one,0,0);f(one,1,0);f(two,0,0);f(two,2,0);
    for(int x=0;x<5;++x)f(merged,x,0);
    const std::vector<FeatureWindow> entire{{0,5}};
    auto oldOne=filmPatchPicture(one,merged,entire),oldTwo=filmPatchPicture(two,merged,entire);
    chk(oldOne&&oldTwo&&oldOne->patches==oldTwo->patches&&oldOne->labels==oldTwo->labels,
        "baseline shared-count view cannot distinguish correspondence");
    auto newOne=filmPatchOverlap(one,merged,entire),newTwo=filmPatchOverlap(two,merged,entire);
    chk(newOne&&newTwo&&newOne->counts==newTwo->counts&&newOne->after[0].peers==1&&
        newTwo->after[0].peers==2&&newOne->links.size()==1&&newTwo->links.size()==2,
        "overlap graph distinguishes identical baseline aggregate");
    // Exhaustive 2x3 binary endpoint masks. Every overlap graph is checked
    // against an independent dense oracle; reverse laws and gap windows too.
    const std::vector<FeatureWindow> w{{0,1},{2,3}};
    for(unsigned i=0;i<64;++i)for(unsigned j=0;j<64;++j){
        auto x=blank(3,2),y=x;
        for(unsigned k=0;k<6;++k){
            if(i&(1u<<k))x.cells[k]=Material::Film;
            else if(k&1)x.cells[k]=Material::Mask;
            if(j&(1u<<k))y.cells[k]=Material::Film;
            else if(k&1)y.cells[k]=Material::InP;
        }
        auto z=filmPatchOverlap(x,y,w),zz=filmPatchOverlap(y,x,w);
        chk(bool(z)&&bool(zz),"exhaustive valid endpoints");oracle(x,y,*z,w);reversal(*z,*zz);
    }
    // Canonical toy Session at its existing default demonstration behavior,
    // using saved, actually committed pictures, not predicted process history.
    Session s;s.sample(Sample::Coating);
    const auto width=s.lab().section().width;
    const std::vector<FeatureWindow> all{{0,width}};
    chk(s.select(Mode::ALD),"existing demonstration mode");
    for(unsigned i=0;i<4;++i)s.step();
    const auto first=s.lab().section();
    chk(first.count()[static_cast<unsigned>(Material::Film)]>0,"actual committed picture");
    s.step();auto pending=filmPatchOverlap(first,s.lab().section(),all);
    chk(s.pendingSurface()!=nullptr&&pending&&pending->counts.beforeOnly==0&&pending->counts.afterOnly==0,
        "pending proposal invisible to explicit overlap");
    for(unsigned i=0;i<3;++i)s.step();
    const auto second=s.lab().section();
    const auto saved=bytes(s);
    auto real=filmPatchOverlap(first,second,all);chk(bool(real),"actual explicit snapshots");
    oracle(first,second,*real,all);
    chk(real->counts.shared>0&&real->counts.afterOnly>0&&real->counts.beforeOnly==0,"actual changed colour overlap");
    auto observed=observeFilmPatchOverlap(s,all);
    chk(observed&&bytes(s)==saved&&observed->committedEntries==s.lab().history().size()&&
        observed->pendingSurface==(s.pendingSurface()!=nullptr),"read-only committed Session metadata");
    std::istringstream in(saved);bool legacy=true;auto reopen=Session::load(in,legacy);
    auto again=filmPatchOverlap(first,reopen.lab().section(),all);
    chk(!legacy&&bytes(reopen)==saved&&again&&again->links==real->links&&again->counts==real->counts,
        "canonical reopen correspondence exact");
    s.reset();
    auto reset=observeFilmPatchOverlap(s,all);
    chk(reset&&!reset->committedEntries&&!reset->pendingSurface&&reset->counts.beforeOnly==0&&
        reset->counts.afterOnly==0,"reset comparison identity");
    std::cout<<"Virtual film patch overlap PASS "<<checks
        <<" checks; 4096 endpoint pairs; actual committed shared "<<real->counts.shared
        <<" and after-only "<<real->counts.afterOnly<<" fictional colour coordinates\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}

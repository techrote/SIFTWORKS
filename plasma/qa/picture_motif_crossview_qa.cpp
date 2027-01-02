// SPDX-License-Identifier: GPL-3.0-only
// Independent linked observation QA: only fictional, unitless palette cells.
#include "app/picture_motif_view.hpp"
#include "processes/picture_column_trace.hpp"
#include <cstdio>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <tuple>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void check(bool b,const char* what){++checks;if(!b)throw std::runtime_error(what);}
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
std::string arg(MotifBox t,MotifBox r){std::ostringstream o;o<<t.left<<' '<<t.top<<' '<<t.right<<' '<<t.bottom<<' '<<r.left<<' '<<r.top<<' '<<r.right<<' '<<r.bottom;return o.str();}
std::optional<std::string> query(const Session& s,const std::string& q){
    std::istringstream in(q);return pictureMotifText(s,in);
}
using Origin=std::tuple<int,int,std::string>;
struct Oracle {std::array<unsigned long long,4> counts{};std::vector<Origin> origins;};
Oracle expected(const Section& a,const Section& b,MotifBox t,MotifBox r) {
    // Copy the original tile into a separate row sequence, then compare raw slices.
    const int w=t.right-t.left,h=t.bottom-t.top;
    auto tile=[&](const Section& p,int x,int y){
        std::vector<Material> out;out.reserve(w*h);
        for(int k=0;k<h;++k){
            auto first=p.cells.begin()+std::size_t(y+k)*p.width+x;
            out.insert(out.end(),first,first+w);
        }
        return out;
    };
    const auto needle=tile(a,t.left,t.top);
    Oracle out;
    const char* classes[]={"neither","lost","gained","both"};
    for(int y=r.top;y+h<=r.bottom;++y)for(int x=r.left;x+w<=r.right;++x){
        const auto k=unsigned(tile(a,x,y)==needle)+2u*unsigned(tile(b,x,y)==needle);
        ++out.counts[k];if(k)out.origins.emplace_back(x,y,classes[k]);
    }
    return out;
}
struct PageInfo {
    std::array<unsigned long long,4> counts{};
    unsigned long long total=0,page=0,pages=0,begin=0,end=0,entries=0;
    bool pending=false;
    std::vector<Origin> origins;
};
PageInfo parse(const std::string& body) {
    std::istringstream input(body);std::string l;PageInfo p;
    bool header=false,history=false,census=false,page=false,footer=false;
    while(std::getline(input,l)){
        if(l.starts_with("Fictional exact palette motif |"))header=true;
        else if(l.starts_with("Committed entries: ")){
            char pending[5]{};
            history=std::sscanf(l.c_str(),"Committed entries: %llu | pending excluded: %4s",&p.entries,pending)==2;
            check(history&&(std::string(pending)=="yes"||std::string(pending)=="no"),"committed provenance parse");
            p.pending=std::string(pending)=="yes";
        }else if(l.starts_with("Motif census: ")){
            census=std::sscanf(l.c_str(),"Motif census: neither %llu | lost %llu | gained %llu | both %llu",&p.counts[0],&p.counts[1],&p.counts[2],&p.counts[3])==4;
        }else if(l.starts_with("Motif matching origins: ")){
            page=std::sscanf(l.c_str(),"Motif matching origins: %llu | page %llu of %llu (zero based) | shown [%llu,%llu)",&p.total,&p.page,&p.pages,&p.begin,&p.end)==5;
        }else if(l.starts_with("Origin ")){
            std::istringstream line(l);std::string prefix,status,extra;int x,y;
            check(bool(line>>prefix>>x>>y>>status)&&!(line>>extra),"origin consists of a single coordinate/status");
            p.origins.emplace_back(x,y,status);
        }else if(l.starts_with("Read only."))footer=true;
        else check(false,"unrecognized report row");
    }
    check(header&&history&&census&&page&&footer,"complete canonical report");
    return p;
}
unsigned pagesChecked=0,partialTails=0;
Oracle pages(const Session& s,MotifBox tile,MotifBox region){
    auto oracle=expected(s.lab().reference(),s.lab().section(),tile,region);
    const auto q=arg(tile,region);
    const auto n=std::max(std::size_t(1),(oracle.origins.size()+31)/32);
    std::vector<Origin> union_;
    for(std::size_t i=0;i<n;++i){
        auto report=query(s,q+" "+std::to_string(i));
        check(bool(report),"every valid page available");
        const auto p=parse(*report);
        const auto a=i*32,b=std::min(oracle.origins.size(),a+32);
        check(p.total==oracle.origins.size()&&p.page==i&&p.pages==n&&p.begin==a&&p.end==b,"actual zero-based full page boundaries");
        check(p.counts==oracle.counts&&p.entries==s.lab().history().size()&&p.pending==(s.pendingSurface()!=nullptr),"same full census and committed source on every page");
        check(std::vector<Origin>(oracle.origins.begin()+a,oracle.origins.begin()+b)==p.origins,"page actual independent row-major slice");
        union_.insert(union_.end(),p.origins.begin(),p.origins.end());
        ++pagesChecked;
    }
    check(union_==oracle.origins,"all pages concatenated, no omitted or duplicate origin");
    check(!query(s,q+" "+std::to_string(n)),"one-past-last page refused");
    check(query(s,q)==query(s,q+" 0"),"omitted page exactly page zero");
    if(oracle.origins.size()%32)++partialTails;
    return oracle;
}
std::vector<Material> expand(const ColumnTraceStage& s,int begin,int end){
    std::vector<Material> result;int cursor=begin;
    for(auto i:s.intervals){check(i.begin==cursor&&i.end>i.begin&&i.end<=end,"absolute contiguous column run");result.insert(result.end(),i.end-i.begin,i.colour);cursor=i.end;}
    check(cursor==end,"full column extent");
    return result;
}
bool equalRaw(const std::vector<Material>& rows,const Section& picture,int x,int begin){
    for(std::size_t i=0;i<rows.size();++i)
        if(rows[i]!=picture.cells[std::size_t(begin+int(i))*picture.width+x])return false;
    return true;
}
}
int main(){try{
    Session s;
    // Reuse the ordinary toy default workflow for actual endpoints, not real settings.
    for(int i=0;i<3;++i)s.step();
    check(s.captureAfterEtch(),"actual immutable intermediate bookmark");
    check(s.select(Mode::ReferenceDeposit),"ordinary illustrative coating switch");
    for(int i=0;i<6;++i)s.step();
    auto saved=bytes(s);
    const auto& a=s.lab().reference();
    const auto& b=s.lab().section();
    auto* book=s.afterEtch();check(book!=nullptr,"bookmark retained");
    const auto& k=book->section();
    const MotifBox region{3,4,a.width-2,a.height-3};
    std::map<Material,MotifBox> tiles;
    for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x)
        tiles.try_emplace(a.cells[std::size_t(y)*a.width+x],MotifBox{x,y,x+1,y+1});
    std::uint64_t changed=0,missingNew=0,area=0,lost=0,gained=0;
    Counts refCount{},liveCount{};
    for(int x=region.left;x<region.right;++x){
        auto t=observePictureColumnTrace(s,x,region.top,region.bottom);
        check(bool(t)&&t->bookmarked&&t->changedAtBookmark&&t->changedSinceBookmark,"actual three-stage column readout");
        check(t->committedEntries==s.lab().history().size()&&!t->pendingSurface,"column committed provenance");
        auto ra=expand(t->reference,region.top,region.bottom),rb=expand(t->current,region.top,region.bottom),rk=expand(*t->bookmarked,region.top,region.bottom);
        check(equalRaw(ra,a,x,region.top)&&equalRaw(rb,b,x,region.top)&&equalRaw(rk,k,x,region.top),"all column runs agree with independent raw picture");
        std::uint64_t ac=0,ak=0,kc=0;
        for(std::size_t i=0;i<ra.size();++i){
            ++refCount[unsigned(ra[i])];++liveCount[unsigned(rb[i])];++area;
            ac+=ra[i]!=rb[i];ak+=ra[i]!=rk[i];kc+=rk[i]!=rb[i];
            if(ra[i]!=rb[i]&&!tiles.contains(rb[i]))++missingNew;
        }
        check(t->changedFromReference==ac&&*t->changedAtBookmark==ak&&*t->changedSinceBookmark==kc,"cross-view independent three comparison counts");
        changed+=ac;
    }
    check(tiles.size()>=3,"actual varied reference palette");
    for(auto [m,t]:tiles){
        auto p=pages(s,t,region);
        check(p.counts[1]+p.counts[3]==refCount[unsigned(m)]&&p.counts[2]+p.counts[3]==liveCount[unsigned(m)],"single-cell motif census equals independently reconstructed columns");
        check(p.counts[0]+p.counts[1]+p.counts[2]+p.counts[3]==area,"candidate area exactly conserved");
        lost+=p.counts[1];gained+=p.counts[2];
    }
    check(changed>0&&lost==changed&&gained+missingNew==changed,"all lost motifs exactly account for changed cells, gained plus newly introduced colours equal same change count");
    const auto materialTiles=tiles.size();
    // Distinct nonuniform 2x2 motif, avoiding the prior empty-only console fixture.
    bool nonuniform=false;
    for(int y=region.top;y+1<region.bottom&&!nonuniform;++y)for(int x=region.left;x+1<region.right&&!nonuniform;++x){
        auto m=a.cells[std::size_t(y)*a.width+x];
        if(a.cells[std::size_t(y)*a.width+x+1]==m&&a.cells[std::size_t(y+1)*a.width+x]==m&&a.cells[std::size_t(y+1)*a.width+x+1]==m)continue;
        auto o=pages(s,{x,y,x+2,y+2},region);
        check(!o.origins.empty(),"nonuniform original pattern found");
        nonuniform=true;
    }
    check(nonuniform&&partialTails>0,"nonuniform motif and nontrivial last page covered");
    // Valid no-result rather than an invalid request: choose a single cell whose
    // original and committed colours differ from the selected original tile.
    bool noMatch=false;
    for(auto [m,t]:tiles){
        for(int y=region.top;y<region.bottom&&!noMatch;++y)for(int x=region.left;x<region.right&&!noMatch;++x){
            const auto i=std::size_t(y)*a.width+x;
            if(a.cells[i]!=m&&b.cells[i]!=m){
                auto o=pages(s,t,{x,y,x+1,y+1});
                check(o.counts==std::array<unsigned long long,4>{1,0,0,0}&&o.origins.empty(),"legitimate empty page distinguishes no match from refusal");
                noMatch=true;
            }
        }
        if(noMatch)break;
    }
    check(noMatch,"zero-result fixture exercised");
    const auto first=tiles.begin()->second;
    const auto q=arg(first,region);
    for(const auto& suffix:{" -1"," 0.5"," 18446744073709551615"," 0 extra"," not-a-page"})
        check(!query(s,q+suffix),"invalid page text refused");
    check(!query(s,arg(first,{region.left,region.top,a.width+1,region.bottom})),"out-of-bounds region refused");
    check(bytes(s)==saved,"all interactive queries byte-exact read-only");
    std::istringstream in(saved);bool legacy=true;auto reopened=Session::load(in,legacy);
    check(!legacy&&query(reopened,q)==query(s,q)&&bytes(reopened)==saved,"ordinary persisted state restores identical canonical query");
    // Ensure a newly replaced identity does not retain the old picture's census.
    reopened.sample(Sample::Coating);
    const auto& rr=reopened.lab().reference();
    MotifBox all{0,0,rr.width,rr.height};
    const auto replacement=pages(reopened,{0,0,1,1},all);
    check(replacement.counts[1]==0&&replacement.counts[2]==0&&replacement.origins.size()>0,"fresh replacement has no retained historical differences");
    std::cout<<"Independent linked motif/column QA PASS "<<checks
             <<" checks; colours "<<materialTiles<<"; clipped "<<area
             <<" cells; changed "<<changed<<"; lost "<<lost<<"; gained "<<gained
             <<"; introduced-colour "<<missingNew<<"; full pages "<<pagesChecked
             <<"; partial tails "<<partialTails<<'\n';
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}


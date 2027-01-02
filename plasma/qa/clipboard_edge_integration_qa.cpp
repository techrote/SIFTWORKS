// SPDX-License-Identifier: GPL-3.0-only
// Independent integration QA: clipboard geometry -> canonical fictional Session
// -> orthogonal picture-edge readout, not physical material or equipment data.
#include "../app/fresh_picture_authoring.hpp"
#include "../processes/picture_edge_view.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void q(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
constexpr char palette[]=".IMFCGAS";
std::string authored(int w,int h){
    std::ostringstream s;s<<"SIFTWORKS-PICTURE 1\r\n"<<w<<' '<<h<<"\r\n";
    for(int y=0;y<h;++y){
        for(int x=0;x<w;++x)s<<palette[y<h/3?0:1+(x+3*y)%7];
        s<<"\r\n";
    }
    return s.str();
}
// Independent coordinate enumeration (each cell inspects its *preceding*
// neighbour, then attributes the edge to that neighbour's anchor region).
std::array<PictureEdgeCensus,2> independent(const Section& a,const Section& b,
                                             FeatureWindow w) {
    std::array<PictureEdgeCensus,2> count{};
    for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x)for(int dir=0;dir<2;++dir){
        int px=x-(dir==0),py=y-(dir==1);
        if(px<0||py<0||px<w.begin||px>=w.end)continue;
        auto i=static_cast<unsigned>(a.cells[py*a.width+px]);
        auto j=static_cast<unsigned>(a.cells[y*a.width+x]);
        auto k=static_cast<unsigned>(b.cells[py*b.width+px]);
        auto l=static_cast<unsigned>(b.cells[y*b.width+x]);
        auto& row=count[dir];
        ++row.before[i][j];++row.after[k][l];
        // Encode truth table independently of production branch classification.
        bool changed=i!=k||j!=l;
        unsigned bin=changed?(i==j?(k==l?4u:1u):(k==l?2u:3u)):0u;
        ++row.transitions[bin];
    }
    return count;
}
auto audit(const Session& s){
    auto before=pictureSnapshot(s);
    const auto ws=s.regions().empty()?std::vector<FeatureWindow>{{0,s.lab().reference().width}}:s.regions();
    auto rows=observePictureEdges(s,ws);
    q(rows&&rows->regions.size()==ws.size(),"current canonical windows accepted");
    q(rows->committedEntries==s.lab().history().size(),"history metadata agrees");
    q(rows->pendingSurface==bool(s.pendingSurface()),"pending metadata agrees");
    const auto& a=s.lab().reference();const auto& b=s.lab().section();
    std::array<PictureEdgeCensus,2> sum{};
    for(std::size_t n=0;n<rows->regions.size();++n){
        auto& row=rows->regions[n];auto expected=independent(a,b,ws[n]);
        q(row.window.begin==ws[n].begin&&row.window.end==ws[n].end,"exact region");
        for(unsigned d=0;d<2;++d){
            q(row.directions[d]==expected[d],"full independent regional pair and transition census");
            for(unsigned i=0;i<material_count;++i)for(unsigned j=0;j<material_count;++j){
                sum[d].before[i][j]+=row.directions[d].before[i][j];
                sum[d].after[i][j]+=row.directions[d].after[i][j];
            }
            for(unsigned k=0;k<pictureEdgeClasses;++k)sum[d].transitions[k]+=row.directions[d].transitions[k];
        }
    }
    q(sum==independent(a,b,{0,a.width}),"canonical window partition retains edges");
    q(pictureSnapshot(s)==before,"readout does not mutate session");
    return sum;
}
Session reopen(const Session& s){
    auto b=pictureSnapshot(s);std::istringstream in(b);bool legacy=true;
    auto next=Session::load(in,legacy);
    q(!legacy&&pictureSnapshot(next)==b,"ordinary exact save/reopen");
    return next;
}
Session fixture(int w,int h){
    Session s;auto d=FreshPictureDraft::begin(s);auto old=pictureSnapshot(s);
    q(d&&d->addClipboard({authored(w,h),0,0,examples::MotifPaste::ReplaceAll,true}),"real clipboard staged");
    q(pictureSnapshot(s)==old,"draft remains uncommitted");
    q(d->accept(s,true),"canonical authoring accepted");
    q(s.lab().reference().width==w&&s.lab().reference().height==h,"fresh custom dimensions");
    q(s.lab().reference()==s.lab().section()&&s.lab().history().empty(),"fresh canonical reference");
    return s;
}
}
int main()try{
    for(auto [w,h]:std::array<std::pair<int,int>,6>{{{1,1},{1,7},{7,1},{2,3},{3,2},{17,9}}}){
        auto s=fixture(w,h);auto counts=audit(s);
        q(counts[0].transitions[0]==std::uint64_t(w-1)*h,"all initial horizontal exact");
        q(counts[1].transitions[0]==std::uint64_t(h-1)*w,"all initial vertical exact");
        q(audit(reopen(s))==counts,"asymmetric imported geometry survives save and diagnostic");
        q(!observePictureEdges(s,std::array<FeatureWindow,1>{{{0,w+1}}}),"outgrown window refused");
        s.reset();q(s.regions().empty()&&!observePictureEdges(s,s.regions()),"reset intentionally clears workflow regions");q(audit(s)==counts,"explicit full-picture reset retains imported geometry");
    }
    // Larger non-square picture for actual process-state integration.
    // Ordinary defaults only; this is fictional palette software.
    auto s=fixture(17,9);
    auto initial=audit(s);
    q(s.select(Mode::ALD),"select existing toy surface transaction");
    for(unsigned i=0;i<3;++i){
        s.step();
        q(s.pendingSurface()!=nullptr,"uncommitted pending phase");
        q(audit(s)==initial,"uncommitted activity cannot appear as picture adjacency change");
        auto re=reopen(s);
        q(audit(re)==initial&&re.pendingSurface()!=nullptr,"pending reopen preserves observation");
        s=std::move(re);
    }
    s.step();auto after=audit(s);
    q(!s.pendingSurface()&&s.lab().history().size()==1,"actual committed history");
    q(after!=initial,"actual changed custom picture adjacency");
    q(audit(reopen(s))==after,"completed picture diagnostic survives reopen");
    s.reset();q(audit(s)==initial,"reset to original imported picture");
    // Near maximum aspect ratio confirms no divide-by-width/empty-horizontal bug.
    auto tall=fixture(1,512);auto tallCounts=audit(tall);
    q(tallCounts[0].transitions[0]==0&&tallCounts[1].transitions[0]==511,"tall imported picture has only vertical edges");
    auto wide=fixture(512,1);auto wideCounts=audit(wide);
    q(wideCounts[0].transitions[0]==511&&wideCounts[1].transitions[0]==0,"wide imported picture has only horizontal edges");
    std::cout<<"Clipboard-to-canonical edge QA PASS "<<checks<<" checks. Changed horizontal="
        <<(after[0].transitions[1]+after[0].transitions[2]+after[0].transitions[3]+after[0].transitions[4])
        <<" vertical="<<(after[1].transitions[1]+after[1].transitions[2]+after[1].transitions[3]+after[1].transitions[4])<<"\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<checks<<": "<<e.what()<<"\n";return 1;}


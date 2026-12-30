// SPDX-License-Identifier: GPL-3.0-only
#include "lab.hpp"
#include <algorithm>
#include <iomanip>
#include <istream>
#include <ostream>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace sift::plasma {
namespace {
constexpr std::uint64_t maxStock=1000000000, maxTicks=100000;
unsigned id(Material m) { return static_cast<unsigned>(m); }
bool specimenName(const std::string& s) {
    return !s.empty() && s.size() <= 96 && std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32 && c<127;});
}
void require(bool condition, const char* msg) { if (!condition) throw std::runtime_error(msg); }
std::uint64_t total(const Counts& c) { return std::accumulate(c.begin(),c.end(),std::uint64_t{0}); }
void writeControls(std::ostream& out,const Controls& c) {
    out<<static_cast<unsigned>(c.operation)<<' '<<c.source<<' '<<c.bias<<' '<<c.spread<<' ';
}
Controls readControls(std::istream& in) {
    Controls c; unsigned op;
    require(bool(in>>op>>c.source>>c.bias>>c.spread) && op<=1,"invalid controls");
    c.operation=static_cast<Operation>(op); require(c.valid(),"out of range controls"); return c;
}
void writeProfile(std::ostream& out,const SourceProfile& p) {
    out<<p.packetsPerStep<<' '<<p.directFraction<<' '<<p.directSpread<<' '<<p.neutralSpread<<' '<<p.tilt<<' ';
    for(auto v:p.etchYield) out<<v<<' ';
    out<<p.depositYield<<' '<<id(p.depositMaterial)<<' ';
}
SourceProfile readProfile(std::istream& in) {
    SourceProfile p; unsigned material;
    require(bool(in>>p.packetsPerStep>>p.directFraction>>p.directSpread>>p.neutralSpread>>p.tilt),"invalid profile");
    for(auto& v:p.etchYield)require(bool(in>>v),"invalid yield");
    require(bool(in>>p.depositYield>>material) && material<material_count,"invalid deposition");
    p.depositMaterial=static_cast<Material>(material);require(p.valid(),"out of range profile");return p;
}
void writeSection(std::ostream& out,const Section& s) {
    out<<s.width<<' '<<s.height<<' '<<std::quoted(s.specimen)<<'\n';
    for(int y=0;y<s.height;y++){ for(int x=0;x<s.width;x++) out<<char('0'+id(s.at(x,y))); out<<'\n'; }
}
Section readSection(std::istream& in) {
    Section s; require(bool(in>>s.width>>s.height>>std::quoted(s.specimen)),"invalid section header");
    require(s.width>0&&s.width<=512&&s.height>0&&s.height<=512&&specimenName(s.specimen),"invalid section size/name");
    s.cells.reserve(static_cast<std::size_t>(s.width)*s.height);
    for(int y=0;y<s.height;y++){ std::string row; require(bool(in>>row)&&row.size()==static_cast<std::size_t>(s.width),"invalid section row");
        for(char c:row){require(c>='0'&&c<'0'+static_cast<int>(material_count),"invalid material");s.cells.push_back(static_cast<Material>(c-'0'));}}
    return s;
}
struct RayHit { int index=-1, previous=-1; };
RayHit trace(const Section& s, int x, int slope) {
    // Fixed-point grid traversal. Horizontal crossings are tested before the
    // next downward cell; this conservative stair-step rule cannot jump through
    // an occupied corner. No periodic wrap or substrate teleport.
    int last=-1, xi=x, fixed=x*100+50;
    auto inspect=[&](int xx,int yy)->RayHit {
        if(!s.inside(xx,yy))return {-2,last};
        const int idx=yy*s.width+xx;
        if(s.cells[idx]!=Material::Empty)return {idx,last};
        last=idx;return {-1,last};
    };
    for(int y=0;y<s.height;y++){
        auto r=inspect(xi,y); if(r.index!=-1) return r;
        fixed+=slope;
        if(fixed<0 || fixed>=s.width*100) return {-2,last};
        const int nx=fixed/100;
        if(nx!=xi) {
            r=inspect(nx,y); if(r.index!=-1)return r;
            xi=nx;
        }
    }
    return {-2,last};
}
int firstSolid(const Section& s,int x) {
    for(int y=0;y<s.height;y++)if(s.at(x,y)!=Material::Empty)return y;
    return s.height;
}
unsigned packetLimit(const Controls& c,const SourceProfile& p) {
    return (p.packetsPerStep*c.source+99)/100;
}
}
bool Section::valid() const {
    if(width<1||width>512||height<1||height>512||!specimenName(specimen)||
       cells.size()!=static_cast<std::size_t>(width)*height)return false;
    return std::all_of(cells.begin(),cells.end(),[](Material m){return id(m)<material_count;});
}
bool Section::inside(int x,int y)const{return x>=0&&y>=0&&x<width&&y<height;}
Material Section::at(int x,int y)const{
    if(!inside(x,y))throw std::out_of_range("section cell");
    return cells[static_cast<std::size_t>(y)*width+x];
}
Counts Section::count()const{Counts c{};for(auto m:cells){if(id(m)>=material_count)throw std::logic_error("invalid cell");++c[id(m)];}return c;}
Section inpRidge(){
    Section s{96,48,"InP patterned ridge (illustrative)",std::vector<Material>(96*48,Material::Empty)};
    for(int y=20;y<s.height;y++)for(int x=0;x<s.width;x++)s.cells[y*s.width+x]=Material::InP;
    // Two equal exposed gaps flank a raised center mask; a separate narrow
    // opening on each side produces visibly different access in wider rays.
    for(int y=17;y<20;y++)for(int x=0;x<s.width;x++){
        if(x<12||(x>=22&&x<39)||(x>=57&&x<74)||x>=84)
            s.cells[y*s.width+x]=Material::Mask;
    }
    return s;
}
bool Controls::valid()const{return static_cast<unsigned>(operation)<=1&&source<=100&&bias<=100&&spread<=100;}
bool SourceProfile::valid()const{
    return packetsPerStep<=4096&&directFraction<=100&&directSpread<=100&&neutralSpread<=100
        &&tilt>=-100&&tilt<=100&&std::all_of(etchYield.begin(),etchYield.end(),[](unsigned n){return n<=100;})
        &&etchYield[id(Material::Empty)]==0&&etchYield[id(Material::Mask)]==0&&depositYield<=100
        &&id(depositMaterial)<material_count&&depositMaterial!=Material::Empty&&depositMaterial!=Material::Mask;
}
SourceProfile referenceProfile(const Controls& c) {
    if(!c.valid())throw std::invalid_argument("controls");
    SourceProfile p; p.directFraction=c.bias; p.directSpread=c.spread; p.neutralSpread=100;
    for(unsigned i=0;i<material_count;i++)p.etchYield[i]=p.etchYield[i]*(20+80*c.bias/100)/100;
    p.depositYield=85;return p;
}
Lab::Lab(Section s,std::uint64_t seed,std::uint64_t etchStock,std::uint64_t filmStock)
    :reference_(std::move(s)),current_(reference_),initialSeed_(seed),rng_(seed),etchStock_(etchStock),filmStock_(filmStock){
    if(!reference_.valid()||!seed||etchStock>maxStock||filmStock>maxStock)throw std::invalid_argument("invalid reference/stock");
}
unsigned Lab::draw(unsigned limit){
    rng_^=rng_>>12;rng_^=rng_<<25;rng_^=rng_>>27;
    return static_cast<unsigned>((rng_*2685821657736338717ULL)%limit);
}
bool Lab::setControls(Controls c){if(!c.valid())return false;controls_=c;return true;}
Delta Lab::step(){return step(referenceProfile(controls_));}
Delta Lab::step(const SourceProfile& p){
    if(!p.valid())throw std::invalid_argument("invalid profile");
    if(ticks_>=maxTicks)throw std::runtime_error("history capacity reached; save or reset");
    Delta d; const bool etch=controls_.operation==Operation::Etch;
    const auto n=std::min<std::uint64_t>(packetLimit(controls_,p),etch?etchRemaining():filmRemaining());
    // Commit capacity before physical mutation (avoid state/history divergence).
    if(history_.size()==history_.capacity()) history_.reserve(std::max<std::size_t>(1,history_.size()*2));
    for(std::uint64_t i=0;i<n;i++){
        ++d.emitted;
        const bool direct=draw(100)<p.directFraction;
        const unsigned spread=direct?p.directSpread:p.neutralSpread;
        const int slope=std::clamp(p.tilt+static_cast<int>(draw(2*spread+1))-static_cast<int>(spread),-100,100);
        const int x=static_cast<int>(draw(static_cast<unsigned>(current_.width)));
        const auto hit=trace(current_,x,slope);
        if(hit.index<0){++d.escaped;continue;}
        Material m=current_.cells[hit.index];
        if(etch){
            const auto yield=p.etchYield[id(m)];
            if(yield==0){++d.blocked;continue;}
            if(draw(100)>=yield){++d.rejected;continue;}
            current_.cells[hit.index]=Material::Empty;++d.etched;++ledger_.removed[id(m)];
        }else{
            if(hit.previous<0){++d.blocked;continue;}
            if(draw(100)>=p.depositYield){++d.rejected;continue;}
            current_.cells[hit.previous]=p.depositMaterial;++d.deposited;++ledger_.added[id(p.depositMaterial)];
        }
    }
    if(etch)ledger_.emittedEtch+=d.emitted;else ledger_.emittedFilm+=d.emitted;
    ledger_.acceptedEtch+=d.etched;ledger_.acceptedFilm+=d.deposited;
    ledger_.escaped+=d.escaped;ledger_.blocked+=d.blocked;ledger_.rejected+=d.rejected;
    ++ticks_;history_.push_back({controls_,p,d});return d;
}
void Lab::reset(){current_=reference_;ledger_={};ticks_=0;rng_=initialSeed_;history_.clear();}
Diagnostics Lab::diagnostics()const{
    Diagnostics d;d.occupancy=current_.count(); d.removed=ledger_.removed;d.added=ledger_.added;
    for(int x=0;x<current_.width;x++){
        const int a=firstSolid(reference_,x),b=firstSolid(current_,x);
        if(b<current_.height&&current_.at(x,b)!=Material::Mask)++d.exposedColumns;
        if(b>a)d.maxNetRecess=std::max(d.maxNetRecess,static_cast<unsigned>(b-a));
        if(a>b)d.maxNetGrowth=std::max(d.maxNetGrowth,static_cast<unsigned>(a-b));
    }
    return d;
}
bool Lab::balanced()const{
    if(!reference_.valid()||!current_.valid()||reference_.width!=current_.width||reference_.height!=current_.height||
       reference_.specimen!=current_.specimen||ledger_.emittedEtch>etchStock_||ledger_.emittedFilm>filmStock_||
       ledger_.acceptedEtch>ledger_.emittedEtch||ledger_.acceptedFilm>ledger_.emittedFilm||
       ledger_.escaped>maxStock*2||ledger_.blocked>maxStock*2||ledger_.rejected>maxStock*2||
       ledger_.removed[id(Material::Empty)]||ledger_.added[id(Material::Empty)]||
       ledger_.removed[id(Material::Mask)]||ledger_.added[id(Material::Mask)])return false;
    // Aggregate inventory alone cannot justify relocated cells when no operation accepted.
    if(!ledger_.acceptedEtch&&!ledger_.acceptedFilm&&reference_.cells!=current_.cells)return false;
    if(!ledger_.emittedEtch&&!ledger_.emittedFilm&&rng_!=initialSeed_)return false;
    const auto before=reference_.count(),after=current_.count();
    for(unsigned i=1;i<material_count;i++){
        if(ledger_.removed[i]>maxStock||ledger_.added[i]>maxStock||
           before[i]+ledger_.added[i]!=after[i]+ledger_.removed[i])return false;
    }
    for(std::size_t i=0;i<reference_.cells.size();i++)
        if((reference_.cells[i]==Material::Mask)!=(current_.cells[i]==Material::Mask))return false;
    return ledger_.acceptedEtch==total(ledger_.removed)&&ledger_.acceptedFilm==total(ledger_.added)
      &&ledger_.emittedEtch+ledger_.emittedFilm==ledger_.acceptedEtch+ledger_.acceptedFilm+
         ledger_.escaped+ledger_.blocked+ledger_.rejected&&ticks_==history_.size();
}
void Lab::save(std::ostream& out)const{
    out<<"SIFT_PLASMA 1\n"<<initialSeed_<<' '<<rng_<<' '<<etchStock_<<' '<<filmStock_<<' '<<ticks_<<'\n';
    writeControls(out,controls_);out<<'\n';writeSection(out,reference_);writeSection(out,current_);
    out<<ledger_.emittedEtch<<' '<<ledger_.emittedFilm<<' '<<ledger_.acceptedEtch<<' '<<ledger_.acceptedFilm<<' '
       <<ledger_.escaped<<' '<<ledger_.blocked<<' '<<ledger_.rejected<<'\n';
    for(auto n:ledger_.removed)out<<n<<' ';
    for(auto n:ledger_.added)out<<n<<' ';
    out<<'\n';
    for(const auto& e:history_){
        writeControls(out,e.controls);writeProfile(out,e.profile);
        const auto& d=e.delta;out<<d.emitted<<' '<<d.etched<<' '<<d.deposited<<' '<<d.escaped<<' '<<d.blocked<<' '<<d.rejected<<'\n';
    }
    out<<"END\n";if(!out)throw std::runtime_error("snapshot write failed");
}
Lab Lab::load(std::istream& in){
    std::string magic;unsigned version;std::uint64_t seed,rng,etch,film,ticks;
    require(bool(in>>magic>>version)&&magic=="SIFT_PLASMA"&&version==1,"unknown snapshot");
    require(bool(in>>seed>>rng>>etch>>film>>ticks)&&rng&&ticks<=maxTicks,"invalid snapshot header");
    const auto ctl=readControls(in);auto original=readSection(in);auto live=readSection(in);
    Lab lab(std::move(original),seed,etch,film);lab.current_=std::move(live);lab.controls_=ctl;lab.rng_=rng;lab.ticks_=ticks;
    auto& l=lab.ledger_;require(bool(in>>l.emittedEtch>>l.emittedFilm>>l.acceptedEtch>>l.acceptedFilm>>l.escaped>>l.blocked>>l.rejected),"invalid ledger");
    for(auto& n:l.removed)require(bool(in>>n),"invalid removal ledger");
    for(auto& n:l.added)require(bool(in>>n),"invalid addition ledger");
    lab.history_.reserve(static_cast<std::size_t>(ticks));Ledger sums{};
    for(std::uint64_t i=0;i<ticks;i++){
        auto c=readControls(in);auto p=readProfile(in);Delta d;
        require(bool(in>>d.emitted>>d.etched>>d.deposited>>d.escaped>>d.blocked>>d.rejected),"invalid history");
        require(d.emitted<=packetLimit(c,p)&&d.etched<=d.emitted&&d.deposited<=d.emitted&&
          d.escaped<=d.emitted&&d.blocked<=d.emitted&&d.rejected<=d.emitted&&
          d.emitted==d.etched+d.deposited+d.escaped+d.blocked+d.rejected,"unbalanced history");
        bool isEtch=c.operation==Operation::Etch;
        require(isEtch?d.deposited==0:d.etched==0,"invalid history operation");
        if(isEtch)sums.emittedEtch+=d.emitted;else sums.emittedFilm+=d.emitted;
        sums.acceptedEtch+=d.etched;sums.acceptedFilm+=d.deposited;sums.escaped+=d.escaped;sums.blocked+=d.blocked;sums.rejected+=d.rejected;
        lab.history_.push_back({c,p,d});
    }
    require(bool(in>>magic)&&magic=="END","missing end");
    in>>std::ws;require(in.eof(),"trailing snapshot data");
    require(sums.emittedEtch==l.emittedEtch&&sums.emittedFilm==l.emittedFilm&&sums.acceptedEtch==l.acceptedEtch&&
        sums.acceptedFilm==l.acceptedFilm&&sums.escaped==l.escaped&&sums.blocked==l.blocked&&sums.rejected==l.rejected&&lab.balanced(),"unbalanced snapshot");
    return lab;
}
} // namespace sift::plasma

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
void writeProfile(std::ostream& out,const SourceProfile& p,unsigned version) {
    out<<p.packetsPerStep<<' '<<p.directFraction<<' '<<p.directSpread<<' '<<p.neutralSpread<<' '<<p.tilt<<' ';
    for(auto v:p.etchYield) out<<v<<' ';
    out<<p.depositYield<<' '<<id(p.depositMaterial)<<' ';
    if(version>=2)for(auto v:p.damageBonus)out<<v<<' ';
}
SourceProfile readProfile(std::istream& in,unsigned version) {
    SourceProfile p; unsigned material;
    require(bool(in>>p.packetsPerStep>>p.directFraction>>p.directSpread>>p.neutralSpread>>p.tilt),"invalid profile");
    for(auto& v:p.etchYield)require(bool(in>>v),"invalid yield");
    require(bool(in>>p.depositYield>>material) && material<material_count,"invalid deposition");
    p.depositMaterial=static_cast<Material>(material);
    if(version>=2)for(auto& v:p.damageBonus)require(bool(in>>v),"invalid damage bonus");
    require(p.valid(),"out of range profile");return p;
}
void writeSection(std::ostream& out,const Section& s,unsigned version) {
    out<<s.width<<' '<<s.height<<' '<<std::quoted(s.specimen)<<'\n';
    for(int y=0;y<s.height;y++){ for(int x=0;x<s.width;x++) out<<char('0'+id(s.at(x,y))); out<<'\n'; }
    if(version>=2){
        out<<(s.damage.empty()?0:1)<<'\n';
        if(!s.damage.empty()){
            constexpr char digits[]="0123456789abcdef";
            for(int y=0;y<s.height;y++){for(int x=0;x<s.width;x++){const auto q=s.damageAt(x,y);out<<digits[q>>4]<<digits[q&15];}out<<'\n';}
        }
    }
}
Section readSection(std::istream& in,unsigned version) {
    Section s; require(bool(in>>s.width>>s.height>>std::quoted(s.specimen)),"invalid section header");
    require(s.width>0&&s.width<=512&&s.height>0&&s.height<=512&&specimenName(s.specimen),"invalid section size/name");
    s.cells.reserve(static_cast<std::size_t>(s.width)*s.height);
    for(int y=0;y<s.height;y++){ std::string row; require(bool(in>>row)&&row.size()==static_cast<std::size_t>(s.width),"invalid section row");
        for(char c:row){require(c>='0'&&c<'0'+static_cast<int>(material_count),"invalid material");s.cells.push_back(static_cast<Material>(c-'0'));}}
    if(version>=2){
        unsigned present;require(bool(in>>present)&&present<=1,"invalid damage plane presence");
        if(present){
            s.damage.reserve(s.cells.size());
            auto nibble=[](char c)->int {if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;};
            for(int y=0;y<s.height;y++){
                std::string row;require(bool(in>>row)&&row.size()==static_cast<std::size_t>(2*s.width),"invalid severity row");
                for(int x=0;x<s.width;x++){const int a=nibble(row[2*x]),b=nibble(row[2*x+1]);
                    require(a>=0&&b>=0,"invalid severity hex");s.damage.push_back(static_cast<std::uint8_t>((a<<4)|b));}
            }
        }
    }
    require(s.valid(),"invalid damage/section alignment");return s;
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
    if(!std::all_of(cells.begin(),cells.end(),[](Material m){return id(m)<material_count;}))return false;
    if(!damage.empty()){
        if(damage.size()!=cells.size())return false;
        for(std::size_t i=0;i<cells.size();++i)if(damage[i]&&(cells[i]==Material::Empty||cells[i]==Material::Mask))return false;
    }
    return true;
}
bool Section::inside(int x,int y)const{return x>=0&&y>=0&&x<width&&y<height;}
Material Section::at(int x,int y)const{
    if(!inside(x,y))throw std::out_of_range("section cell");
    return cells[static_cast<std::size_t>(y)*width+x];
}
std::uint8_t Section::damageAt(int x,int y)const{
    if(!inside(x,y))throw std::out_of_range("section severity cell");
    return damage.empty()?0:damage.at(static_cast<std::size_t>(y)*width+x);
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
        &&std::all_of(damageBonus.begin(),damageBonus.end(),[](unsigned n){return n<=100;})
        &&damageBonus[id(Material::Empty)]==0&&damageBonus[id(Material::Mask)]==0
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
Delta Lab::step(const SourceProfile& p,const LaunchColumns* field){
    std::vector<unsigned> cumulative;
    unsigned sum=0;
    if(field){
        if(field->size()!=static_cast<std::size_t>(current_.width))throw std::invalid_argument("field width mismatch");
        for(const auto& column:*field)for(auto w:column){
            if(w>0xffffffffu-sum)throw std::invalid_argument("field weight overflow");
            sum+=static_cast<unsigned>(w);cumulative.push_back(sum);
        }
        if(!sum)return {}; // dark field: no emission or history mutation
    }
    if(!p.valid())throw std::invalid_argument("invalid profile");
    if(ticks_>=maxTicks)throw std::runtime_error("history capacity reached; save or reset");
    Delta d; const bool etch=controls_.operation==Operation::Etch;
    const auto n=std::min<std::uint64_t>(packetLimit(controls_,p),etch?etchRemaining():filmRemaining());
    // Commit capacity before physical mutation (avoid state/history divergence).
    if(history_.size()==history_.capacity()) history_.reserve(std::max<std::size_t>(1,history_.size()*2));
    identity_.value=std::make_shared<const char>(0);
    for(std::uint64_t i=0;i<n;i++){
        ++d.emitted;
        const bool direct=draw(100)<p.directFraction;
        const unsigned spread=direct?p.directSpread:p.neutralSpread;
        const int offset=static_cast<int>(draw(2*spread+1))-static_cast<int>(spread);
        int x, slope;
        if(field){
            const auto q=draw(sum);
            const auto i=static_cast<unsigned>(std::upper_bound(cumulative.begin(),cumulative.end(),q)-cumulative.begin());
            x=static_cast<int>(i/3);
            const int lobe=i%3==0?-std::abs(offset):i%3==2?std::abs(offset):offset/2;
            slope=std::clamp(p.tilt+lobe,-100,100);
        }else{
            slope=std::clamp(p.tilt+offset,-100,100);
            x=static_cast<int>(draw(static_cast<unsigned>(current_.width)));
        }
        const auto hit=trace(current_,x,slope);
        if(hit.index<0){++d.escaped;continue;}
        Material m=current_.cells[hit.index];
        if(etch){
            const auto severity=current_.damage.empty()?0u:unsigned(current_.damage[hit.index]);
            // Actual local severity scales a normalized additive acceptance bonus.
            // Integer round-to-nearest matches processes::localAcceptance.
            const auto yield=std::min(100u,p.etchYield[id(m)]+(p.damageBonus[id(m)]*severity+127u)/255u);
            if(yield==0){++d.blocked;continue;}
            if(draw(100)>=yield){++d.rejected;continue;}
            current_.cells[hit.index]=Material::Empty;if(!current_.damage.empty())current_.damage[hit.index]=0;++d.etched;++ledger_.removed[id(m)];
        }else{
            if(hit.previous<0){++d.blocked;continue;}
            if(draw(100)>=p.depositYield){++d.rejected;continue;}
            current_.cells[hit.previous]=p.depositMaterial;if(!current_.damage.empty())current_.damage[hit.previous]=0;++d.deposited;++ledger_.added[id(p.depositMaterial)];
        }
    }
    if(etch)ledger_.emittedEtch+=d.emitted;else ledger_.emittedFilm+=d.emitted;
    ledger_.acceptedEtch+=d.etched;ledger_.acceptedFilm+=d.deposited;
    ledger_.escaped+=d.escaped;ledger_.blocked+=d.blocked;ledger_.rejected+=d.rejected;
    ++ticks_;history_.push_back({controls_,p,d});return d;
}
std::uint64_t Lab::surfaceRemainingA() const {
    std::uint64_t used=0;for(const auto& e:history_)used+=e.emittedA;return 12000-used;
}
std::uint64_t Lab::surfaceCycles() const {
    return std::count_if(history_.begin(),history_.end(),[](const auto& e){return e.surfaceCommit;});
}
Delta Lab::commitSurface(Revision token,const Section& start,const std::vector<std::size_t>& indices,
                         std::uint64_t a,std::uint64_t activated,std::uint64_t b){
    if(token!=revision()||start!=current_)throw std::invalid_argument("stale surface transaction");
    if(a>surfaceRemainingA()||b>filmRemaining()||a>4096||b>4096||activated>a||
       indices.size()>activated||indices.size()>b||ticks_>=maxTicks)
        throw std::invalid_argument("surface transaction stock or history limit");
    auto next=current_;
    for(auto i:indices){
        if(i>=next.cells.size()||next.cells[i]!=Material::Empty)throw std::invalid_argument("invalid surface proposal");
        next.cells[i]=Material::Film;if(!next.damage.empty())next.damage[i]=0;
    }
    SourceProfile p;p.packetsPerStep=4096;p.etchYield.fill(0);p.depositYield=100;
    Delta d;d.emitted=b;d.deposited=indices.size();d.rejected=b-d.deposited;
    if(history_.size()==history_.capacity())history_.reserve(std::max<std::size_t>(1,history_.size()*2));
    auto newIdentity=std::make_shared<const char>(0);
    history_.push_back({{Operation::Deposit,100,0,0},p,d,true,a,activated});
    current_=std::move(next);identity_.value=std::move(newIdentity);
    ledger_.emittedFilm+=b;ledger_.acceptedFilm+=d.deposited;ledger_.added[id(Material::Film)]+=d.deposited;
    ledger_.rejected+=d.rejected;++ticks_;return d;
}
Delta Lab::commitNano(Revision token,const Section& start,const Section& proposed,
                      std::uint64_t emitted,unsigned shape){
    if(token!=revision()||start!=current_)throw std::invalid_argument("stale growth proposal");
    if((shape!=1&&shape!=2)||!emitted||emitted>filmRemaining()||emitted>4096||ticks_>=maxTicks||
       controls_.operation!=Operation::Deposit||!proposed.valid()||
       proposed.width!=current_.width||proposed.height!=current_.height||
       proposed.specimen!=current_.specimen||proposed.damage!=current_.damage)
        throw std::invalid_argument("invalid growth transaction");
    Delta d;d.emitted=emitted;
    for(std::size_t i=0;i<current_.cells.size();++i){
        if(proposed.cells[i]==current_.cells[i])continue;
        if(current_.cells[i]!=Material::Empty||proposed.cells[i]!=Material::Film)
            throw std::invalid_argument("growth may only occupy empty cells");
        ++d.deposited;
    }
    if(d.deposited>emitted)throw std::invalid_argument("growth stock exceeded");
    d.rejected=emitted-d.deposited;
    auto next=proposed;auto newIdentity=std::make_shared<const char>(0);
    if(history_.size()==history_.capacity())history_.reserve(std::max<std::size_t>(1,history_.size()*2));
    SourceProfile p;p.packetsPerStep=4096;p.etchYield.fill(0);p.depositYield=100;
    history_.push_back({{Operation::Deposit,100,0,0},p,d,false,0,0,shape});
    current_=std::move(next);identity_.value=std::move(newIdentity);
    ledger_.emittedFilm+=emitted;ledger_.acceptedFilm+=d.deposited;
    ledger_.added[id(Material::Film)]+=d.deposited;ledger_.rejected+=d.rejected;
    ++ticks_;return d;
}
Delta Lab::commitBeam(Revision token,const Section& start,const Section& proposed,const Delta& d,unsigned state){
    const bool etch=controls_.operation==Operation::Etch;
    if(token!=revision()||start!=current_||!state||state>20||!d.emitted||d.emitted>4096||
       d.emitted>(etch?etchRemaining():filmRemaining())||ticks_>=maxTicks||
       !proposed.valid()||proposed.width!=start.width||proposed.height!=start.height||
       proposed.specimen!=start.specimen||proposed.damage.size()!=start.damage.size()||
       d.emitted!=d.etched+d.deposited+d.escaped+d.blocked+d.rejected)
        throw std::invalid_argument("invalid virtual beam transaction");
    Counts removed{},added{};std::uint64_t er=0,dep=0;
    for(std::size_t i=0;i<start.cells.size();++i){
        auto a=start.cells[i],b=proposed.cells[i];
        if(a==b){if(!start.damage.empty()&&start.damage[i]!=proposed.damage[i])throw std::invalid_argument("beam changed untouched damage");continue;}
        if(!proposed.damage.empty()&&proposed.damage[i])throw std::invalid_argument("beam left damage on changed cell");
        if(etch&&a!=Material::Empty&&a!=Material::Mask&&b==Material::Empty){++removed[id(a)];++er;}
        else if(!etch&&a==Material::Empty&&b==Material::Film){++added[id(b)];++dep;}
        else throw std::invalid_argument("beam changed invalid cell");
    }
    if(er!=d.etched||dep!=d.deposited)throw std::invalid_argument("beam geometry disagrees with event ledger");
    auto next=proposed;auto newIdentity=std::make_shared<const char>(0);
    SourceProfile p;p.packetsPerStep=4096;
    history_.push_back({{controls_.operation,100,0,0},p,d,false,0,0,0,state});
    current_=std::move(next);identity_.value=std::move(newIdentity);
    if(etch)ledger_.emittedEtch+=d.emitted;else ledger_.emittedFilm+=d.emitted;
    ledger_.acceptedEtch+=er;ledger_.acceptedFilm+=dep;
    for(unsigned i=0;i<material_count;++i){ledger_.removed[i]+=removed[i];ledger_.added[i]+=added[i];}
    ledger_.escaped+=d.escaped;ledger_.blocked+=d.blocked;ledger_.rejected+=d.rejected;++ticks_;return d;
}
void Lab::reset(){identity_.value=std::make_shared<const char>(0);current_=reference_;ledger_={};ticks_=0;rng_=initialSeed_;history_.clear();}
Diagnostics Lab::diagnostics()const{
    Diagnostics d;d.occupancy=current_.count(); d.removed=ledger_.removed;d.added=ledger_.added;
    int minTop=current_.height,maxTop=0,minSub=current_.height,maxSub=0;
    for(int x=0;x<current_.width;x++){
        const int a=firstSolid(reference_,x),b=firstSolid(current_,x);
        if(b<current_.height&&current_.at(x,b)!=Material::Mask)++d.exposedColumns;
        if(b>a)d.maxNetRecess=std::max(d.maxNetRecess,static_cast<unsigned>(b-a));
        if(a>b)d.maxNetGrowth=std::max(d.maxNetGrowth,static_cast<unsigned>(a-b));
        int liveTop=current_.height;for(int y=0;y<current_.height;y++)if(current_.at(x,y)!=Material::Empty&&current_.at(x,y)!=Material::Mask){liveTop=y;break;}
        minTop=std::min(minTop,liveTop);maxTop=std::max(maxTop,liveTop);
        int sub=current_.height;for(int y=0;y<current_.height;y++)if(current_.at(x,y)!=Material::Empty&&current_.at(x,y)!=Material::Mask&&current_.at(x,y)!=Material::Film){sub=y;break;}
        minSub=std::min(minSub,sub);maxSub=std::max(maxSub,sub);
        int top=reference_.height;for(int y=0;y<reference_.height;y++)if(reference_.at(x,y)!=Material::Empty&&reference_.at(x,y)!=Material::Mask){top=y;break;}
        if(!reference_.damage.empty())for(int y=top;y<reference_.height;y++)if(auto sev=reference_.damageAt(x,y)){++d.referenceDamagedCells;d.referenceSeveritySum+=sev;}
        if(!current_.damage.empty())for(int y=top;y<current_.height;y++)if(auto sev=current_.damageAt(x,y)){const auto depth=y-top;++d.damagedCells;d.severitySum+=sev;++d.damageDepthBins[depth==0?0:depth<=2?1:depth<=5?2:3];}
    }
    d.surfaceRange=static_cast<unsigned>(maxTop-minTop);d.substrateRange=static_cast<unsigned>(maxSub-minSub);return d;
}
bool Lab::balanced()const{
    if(!reference_.valid()||!current_.valid()||reference_.width!=current_.width||reference_.height!=current_.height||
       reference_.specimen!=current_.specimen||ledger_.emittedEtch>etchStock_||ledger_.emittedFilm>filmStock_||
       ledger_.acceptedEtch>ledger_.emittedEtch||ledger_.acceptedFilm>ledger_.emittedFilm||
       ledger_.escaped>maxStock*2||ledger_.blocked>maxStock*2||ledger_.rejected>maxStock*2||
       ledger_.removed[id(Material::Empty)]||ledger_.added[id(Material::Empty)]||
       ledger_.removed[id(Material::Mask)]||ledger_.added[id(Material::Mask)])return false;
    // Aggregate inventory alone cannot justify relocated cells when no operation accepted.
    if(!ledger_.acceptedEtch&&!ledger_.acceptedFilm&&reference_!=current_)return false;
    if(reference_.damage.empty()!=current_.damage.empty())return false;
    if(!ledger_.emittedEtch&&!ledger_.emittedFilm&&rng_!=initialSeed_)return false;
    const auto before=reference_.count(),after=current_.count();
    for(unsigned i=1;i<material_count;i++){
        if(ledger_.removed[i]>maxStock||ledger_.added[i]>maxStock||
           before[i]+ledger_.added[i]!=after[i]+ledger_.removed[i])return false;
    }
    Counts lostDamageCells{};
    for(std::size_t i=0;i<reference_.cells.size();i++){
        if((reference_.cells[i]==Material::Mask)!=(current_.cells[i]==Material::Mask))return false;
        if(!reference_.damage.empty()){
            const auto a=reference_.damage[i],b=current_.damage[i];
            // No new damage, no partial healing, no transfer between materials.
            if(b&&(b!=a||reference_.cells[i]!=current_.cells[i]))return false;
            if(a&&!b)++lostDamageCells[id(reference_.cells[i])];
        }
    }
    for(unsigned i=0;i<material_count;i++)if(lostDamageCells[i]>ledger_.removed[i])return false;
    return ledger_.acceptedEtch==total(ledger_.removed)&&ledger_.acceptedFilm==total(ledger_.added)
      &&ledger_.emittedEtch+ledger_.emittedFilm==ledger_.acceptedEtch+ledger_.acceptedFilm+
         ledger_.escaped+ledger_.blocked+ledger_.rejected&&ticks_==history_.size();
}
void Lab::save(std::ostream& out)const{
    const bool hasDamage=!reference_.damage.empty()||!current_.damage.empty()||
        std::any_of(history_.begin(),history_.end(),[](const HistoryEntry& e){return std::any_of(e.profile.damageBonus.begin(),e.profile.damageBonus.end(),[](auto v){return v!=0;});});
    const bool nanoHistory=std::any_of(history_.begin(),history_.end(),[](const HistoryEntry& e){return e.nanoShape!=0;});
    const bool beamHistory=std::any_of(history_.begin(),history_.end(),[](const HistoryEntry& e){return e.beamState!=0;});
    const unsigned version=beamHistory?5:nanoHistory?4:surfaceCycles()?3:hasDamage?2:1;
    out<<"SIFT_PLASMA "<<version<<'\n'<<initialSeed_<<' '<<rng_<<' '<<etchStock_<<' '<<filmStock_<<' '<<ticks_<<'\n';
    writeControls(out,controls_);out<<'\n';writeSection(out,reference_,version);writeSection(out,current_,version);
    out<<ledger_.emittedEtch<<' '<<ledger_.emittedFilm<<' '<<ledger_.acceptedEtch<<' '<<ledger_.acceptedFilm<<' '
       <<ledger_.escaped<<' '<<ledger_.blocked<<' '<<ledger_.rejected<<'\n';
    for(auto n:ledger_.removed)out<<n<<' ';
    for(auto n:ledger_.added)out<<n<<' ';
    out<<'\n';
    for(const auto& e:history_){
        writeControls(out,e.controls);writeProfile(out,e.profile,version);
        const auto& d=e.delta;out<<d.emitted<<' '<<d.etched<<' '<<d.deposited<<' '<<d.escaped<<' '<<d.blocked<<' '<<d.rejected;
        if(version>=3)out<<' '<<e.surfaceCommit<<' '<<e.emittedA<<' '<<e.activatedA;
        if(version>=4)out<<' '<<e.nanoShape;
        if(version>=5)out<<' '<<e.beamState;
        out<<'\n';
    }
    out<<"END\n";if(!out)throw std::runtime_error("snapshot write failed");
}
Lab Lab::load(std::istream& in){
    std::string magic;unsigned version;std::uint64_t seed,rng,etch,film,ticks;
    require(bool(in>>magic>>version)&&magic=="SIFT_PLASMA"&&(version==1||version==2||version==3||version==4||version==5),"unknown snapshot");
    require(bool(in>>seed>>rng>>etch>>film>>ticks)&&rng&&ticks<=maxTicks,"invalid snapshot header");
    const auto ctl=readControls(in);auto original=readSection(in,version);auto live=readSection(in,version);
    Lab lab(std::move(original),seed,etch,film);lab.current_=std::move(live);lab.controls_=ctl;lab.rng_=rng;lab.ticks_=ticks;
    auto& l=lab.ledger_;require(bool(in>>l.emittedEtch>>l.emittedFilm>>l.acceptedEtch>>l.acceptedFilm>>l.escaped>>l.blocked>>l.rejected),"invalid ledger");
    for(auto& n:l.removed)require(bool(in>>n),"invalid removal ledger");
    for(auto& n:l.added)require(bool(in>>n),"invalid addition ledger");
    lab.history_.reserve(static_cast<std::size_t>(ticks));Ledger sums{};std::uint64_t totalA=0;
    for(std::uint64_t i=0;i<ticks;i++){
        auto c=readControls(in);auto p=readProfile(in,version);Delta d;
        require(bool(in>>d.emitted>>d.etched>>d.deposited>>d.escaped>>d.blocked>>d.rejected),"invalid history");
        require(d.emitted<=packetLimit(c,p)&&d.etched<=d.emitted&&d.deposited<=d.emitted&&
          d.escaped<=d.emitted&&d.blocked<=d.emitted&&d.rejected<=d.emitted&&
          d.emitted==d.etched+d.deposited+d.escaped+d.blocked+d.rejected,"unbalanced history");
        bool isEtch=c.operation==Operation::Etch;
        require(isEtch?d.deposited==0:d.etched==0,"invalid history operation");
        if(isEtch)sums.emittedEtch+=d.emitted;else sums.emittedFilm+=d.emitted;
        sums.acceptedEtch+=d.etched;sums.acceptedFilm+=d.deposited;sums.escaped+=d.escaped;sums.blocked+=d.blocked;sums.rejected+=d.rejected;
        HistoryEntry e{c,p,d};
        if(version>=3){
            unsigned surface;
            require(bool(in>>surface>>e.emittedA>>e.activatedA)&&surface<=1,"invalid surface history");
            e.surfaceCommit=surface!=0;
            require(e.surfaceCommit?(!isEtch&&c.source==100&&p.depositMaterial==Material::Film&&
                e.emittedA<=4096&&e.activatedA<=e.emittedA&&d.deposited<=e.activatedA&&
                d.emitted==d.deposited+d.rejected&&totalA+e.emittedA<=12000):
                (!e.emittedA&&!e.activatedA),"unbalanced surface history");
            totalA+=e.emittedA;
        }
        if(version>=4){
            require(bool(in>>e.nanoShape)&&e.nanoShape<=2,"invalid growth history");
            require(!e.nanoShape||(!isEtch&&!e.surfaceCommit&&c.source==100&&d.emitted>0&&
                p.depositMaterial==Material::Film&&d.emitted==d.deposited+d.rejected),"unbalanced growth history");
        }
        if(version>=5){
            require(bool(in>>e.beamState)&&e.beamState<=20,"invalid beam state");
            require(!e.beamState||(!e.nanoShape&&!e.surfaceCommit&&c.source==100&&d.emitted>0),"invalid beam history");
        }
        lab.history_.push_back(e);
    }
    require(bool(in>>magic)&&magic=="END","missing end");
    in>>std::ws;require(in.eof(),"trailing snapshot data");
    require(sums.emittedEtch==l.emittedEtch&&sums.emittedFilm==l.emittedFilm&&sums.acceptedEtch==l.acceptedEtch&&
        sums.acceptedFilm==l.acceptedFilm&&sums.escaped==l.escaped&&sums.blocked==l.blocked&&sums.rejected==l.rejected&&lab.balanced(),"unbalanced snapshot");
    return lab;
}
} // namespace sift::plasma

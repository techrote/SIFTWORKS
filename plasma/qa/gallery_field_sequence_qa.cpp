// SPDX-License-Identifier: GPL-3.0-only
// Independent QA of the actual authored virtual gallery + field-backed sequence.
// Numbers are arbitrary toy drawing-cell units, never equipment settings.
#include "../app/experiment_card.hpp"
#include "../app/virtual_authoring.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::examples;
using namespace sift::plasma::processes;
namespace {
unsigned n=0;
void check(bool ok,const char* label){++n;if(!ok)throw std::runtime_error(label);}
template<class T> std::string saved(const T& v){std::ostringstream o;v.save(o);return o.str();}
Session load(const std::string& x){std::istringstream in(x);bool legacy=true;auto s=Session::load(in,legacy);check(!legacy,"native wrapper");return s;}
Session reloaded(const Session& s){auto data=saved(s);auto r=load(data);check(saved(r)==data,"exact reopen");return r;}
void rejectSave(const std::string& data,const char* label){bool rejected=false;try{auto s=load(data);(void)s;}catch(const std::runtime_error&){rejected=true;}check(rejected,label);}
void idle(Session& s){auto before=saved(s);auto d=s.step();check(!d.emitted&&!d.etched&&!d.deposited&&saved(s)==before,"paused or blocked turn inert");}
bool sameDelta(const Delta& a,const Delta& b){return a.emitted==b.emitted&&a.etched==b.etched&&a.deposited==b.deposited&&a.escaped==b.escaped&&a.blocked==b.blocked&&a.rejected==b.rejected;}
bool contains(const std::string& a,const std::string& sub){return a.find(sub)!=std::string::npos;}
void checkField(const Session& s){
    auto* f=s.field();check(f&&f->source==f->sink+f->retained,"actual field source/sink identity");
    std::array<std::uint64_t,3> totals{};for(auto& c:s.fieldColumns())for(unsigned j=0;j<3;j++)totals[j]+=c[j];
    check(totals==f->directions&&totals[0]+totals[1]+totals[2]==f->retained,"projected field inventory exact");
    check(s.fieldColumns().size()==std::size_t(s.lab().reference().width),"projected field width matches new drawing");
}
void checkActual(const Section& before,const Section& after, const Delta& d,Operation op) {
    unsigned count=0;
    for(std::size_t i=0;i<before.cells.size();++i)if(before.cells[i]!=after.cells[i]) {
        check(op==Operation::Etch ? before.cells[i]!=Material::Mask&&before.cells[i]!=Material::Empty&&after.cells[i]==Material::Empty
              : before.cells[i]==Material::Empty&&after.cells[i]==Material::Film,"only physical toy transitions");
        ++count;
    }
    check(count==(op==Operation::Etch?d.etched:d.deposited),"actual changed cells equal native delta");
    check(d.emitted==d.etched+d.deposited+d.escaped+d.blocked+d.rejected,"actual per-turn accounting");
}
void authorAndProtect(Session& s, const GalleryDrawing& drawing, const FieldSpec& field, const std::vector<FeatureWindow>& windows){
    check(s.authorGallery(drawing),"actual edited gallery action");
    check(s.setRegions(windows),"gapped measurement windows");
    check(s.setField(field),"actual field setup");
    checkField(s);
    const auto& r=s.lab().reference();
    check(r.width==72&&r.height==44,"canonical edited drawing extent");
    unsigned cap=0,open=0,enclosed=0;
    for(int y=12;y<30;++y)for(int x=9;x<27;++x)cap+=r.at(x,y)==Material::Empty;
    for(int y=12;y<30;++y)for(int x=45;x<63;++x)open+=r.at(x,y)==Material::Empty;
    for(int y=31;y<35;++y)for(int x=32;x<40;++x)enclosed+=r.at(x,y)==Material::Empty;
    check(cap==2*drawing.left.halfWidth*drawing.left.shallow+drawing.left.halfWidth*drawing.left.extra&&
          open==2*drawing.right.halfWidth*drawing.right.shallow+drawing.right.halfWidth*drawing.right.extra&&enclosed==32,
          "independent coordinate pocket-area tally");
    check(r.at(18,11)==Material::Mask&&r.at(54,11)==Material::Empty,"opposite cap status");
}
// Mutation of one complete header row, not simulator's canonical Lab bytes.
// The two plan rows are the last complete lines preceding the *live*
// Lab magic, which follows the optional quoted bookmark.
std::string alterPlan(const std::string& data,unsigned row,const std::string& value) {
    auto mark=data.rfind("SIFT_PLASMA ");check(mark!=std::string::npos,"native Lab body boundary");
    auto end=mark-1;auto begin=data.rfind('\n',end-1)+1;
    if(row==0){end=begin-1;begin=data.rfind('\n',end-1)+1;}
    return data.substr(0,begin)+value+data.substr(end);
}
}
int main(){try{
    const GalleryDrawing drawing{{7,5,4,false},{9,4,3,true}};
    FieldSpec field;field.family=FieldFamily::DirectedSpot;field.radius=12;field.sourceX=5;field.sinkX=-6;field.sourceWeight=80;field.sinkWeight=20;field.spread=42;
    const std::vector<FeatureWindow> windows{{2,25},{33,39},{48,69}};
    Session manual;authorAndProtect(manual,drawing,field,windows);
    check(manual.select(Mode::CobraICP)&&manual.knob(0,79),"independent ordinary preparation selection");
    unsigned prepTurns=0,filmTurns=0;
    // Distinct multi-turn case, chosen from actual native operation. The two
    // planned goals below equal the independent observed cumulative counts.
    for(int i=0;i<4;++i){auto prior=manual.lab().section();auto d=manual.step();check(d.emitted>0,"actual manual prep");checkActual(prior,manual.lab().section(),d,Operation::Etch);++prepTurns;}
    const unsigned goal0=unsigned(manual.lab().ledger().acceptedEtch);
    check(goal0>0&&manual.lab().history().back().delta.etched>0,"last manual prep turn has real change");
    check(manual.captureAfterEtch(),"actual manual checkpoint");
    const auto bookmark=saved(*manual.afterEtch());
    check(manual.select(Mode::ICPCVD)&&manual.knob(0,61),"independent ordinary coating selection");
    const auto prepared=manual.lab().section();
    for(int i=0;i<4;++i){auto prior=manual.lab().section();auto d=manual.step();check(d.emitted>0,"actual manual film");checkActual(prior,manual.lab().section(),d,Operation::Deposit);++filmTurns;}
    const unsigned goal1=unsigned(manual.lab().ledger().acceptedFilm);
    check(goal1>0&&manual.lab().history().back().delta.deposited>0,"last manual coat turn has real change");
    const auto exactFinal=saved(manual.lab());
    Session sequence;authorAndProtect(sequence,drawing,field,windows);
    const auto source=sequence.lab().reference();
    SequencePlan plan{{Mode::CobraICP,79,goal0,12},{Mode::ICPCVD,61,goal1,12}};
    check(sequence.authorSequence(plan)&&sequence.sequenceProgress().state==SequenceState::Paused,"actual paused plan authored");
    auto before=saved(sequence);
    rejectSave(alterPlan(before,0,"1 78 "+std::to_string(goal0)+" 12"),"tampered planned source disagrees with stored stage");
    rejectSave(alterPlan(before,1,"12 61 "+std::to_string(goal1)+" 12"),"unsupported authored coating mode rejected");
    rejectSave(alterPlan(before,1,"10 61 "+std::to_string(goal1)+" 12"),"different admitted coating mode incompatible with saved source/plan");
    check(!sequence.authorGallery(GalleryDrawing{},true)&&saved(sequence)==before,"active plan blocks replacement atomically");
    check(!sequence.knob(0,1)&&!sequence.setField(std::nullopt)&&!sequence.select(Mode::ReferenceEtch)&&saved(sequence)==before,
          "active controls cannot silently rewrite plan or field");
    idle(sequence);
    check(sequence.resumeSequence(),"explicit resume");
    for(unsigned i=0;i<prepTurns;++i){
        auto previous=sequence.lab().section();auto actual=sequence.step();
        const auto& expected=manual.lab().history()[i].delta;
        check(sameDelta(actual,expected),"same manual prep delta");
        checkActual(previous,sequence.lab().section(),actual,Operation::Etch);
        if(i+1<prepTurns){
            check(sequence.sequenceProgress().stage==0&&!sequence.afterEtch(),"no early transition");
            check(sequence.pauseSequence(),"pause before preparation threshold");
            sequence=reloaded(sequence);idle(sequence);checkField(sequence);check(sequence.resumeSequence(),"resume saved preparation");
        }
    }
    check(sequence.sequenceProgress().stage==1&&sequence.sequenceProgress().turns==0&&
          sequence.sequenceProgress().accepted==0&&saved(*sequence.afterEtch())==bookmark,"first condition freezes exact checkpoint before film");
    check(!sequence.lab().ledger().emittedFilm,"boundary does not pre-spend film");
    sequence=reloaded(sequence);checkField(sequence);
    for(unsigned i=0;i<filmTurns;++i) {
        auto previous=sequence.lab().section();auto actual=sequence.step();
        check(sameDelta(actual,manual.lab().history()[prepTurns+i].delta),"same independent coating delta");
        checkActual(previous,sequence.lab().section(),actual,Operation::Deposit);
        if(i+1<filmTurns){check(sequence.pauseSequence(),"pause in coating");sequence=reloaded(sequence);idle(sequence);check(sequence.resumeSequence(),"resume after coating reopen");}
    }
    check(sequence.sequenceProgress().state==SequenceState::Complete&&saved(sequence.lab())==exactFinal,"actual final Lab matches uninterrupted manual controls");
    check(sequence.lab().reference()==source&&saved(*sequence.afterEtch())==bookmark,"original drawing and bookmark immutable");
    check(sequence.regions().size()==windows.size(),"edited windows retained");
    for(unsigned i=0;i<windows.size();++i)check(sequence.regions()[i].begin==windows[i].begin&&sequence.regions()[i].end==windows[i].end,"edited window endpoints");
    checkField(sequence);check(sequence.lab().balanced(),"actual finished ledger balances");
    const auto& end=sequence.lab().section();
    unsigned cap=0,enclosed=0,openFilm=0;
    for(int y=12;y<30;++y)for(int x=9;x<27;++x)if(source.at(x,y)==Material::Empty){++cap;check(end.at(x,y)==Material::Empty,"closed pocket remains blocked after both stages");}
    for(int y=31;y<35;++y)for(int x=32;x<40;++x){++enclosed;check(end.at(x,y)==Material::Empty,"fixed enclosed pocket unchanged");}
    for(int y=12;y<30;++y)for(int x=45;x<63;++x)if(prepared.at(x,y)==Material::Empty&&end.at(x,y)==Material::Film)++openFilm;
    check(openFilm>0&&cap==98&&enclosed==32,"actual access contrast after integrated sequence");
    before=saved(sequence);
    rejectSave(alterPlan(before,0,"1 79 "+std::to_string(goal0+1)+" 12"),"tampered preparation goal cannot claim checkpoint before it was reached");
    rejectSave(alterPlan(before,1,"11 61 "+std::to_string(goal1)+" 3"),"tampered coating turn limit cannot cover committed turns");
    rejectSave(alterPlan(before,1,"11 61 1 12"),"tampered coating goal cannot permit extra committed turns");
    CardPlan cardPlan;
    auto card=experimentCardText(sequence,cardPlan);
    check(contains(card,"left bay capped, right bay open")&&contains(card,"removal turns 4; film turns 4")&&contains(card,"Frozen checkpoint: step 4"),"real card explains edited cap and committed stages");
    check(saved(sequence)==before,"inspect card is read only");
    auto copy=reloaded(sequence);idle(copy);check(!copy.resumeSequence(),"complete cannot resume");
    check(copy.clearSequence()&&!copy.sequence()&&saved(copy.lab())==exactFinal&&saved(*copy.afterEtch())==bookmark,"explicit removal of plan preserves completed history");
    before=saved(copy);
    check(!copy.authorGallery(drawing)&&saved(copy)==before,"worked trial cannot be replaced without consent");
    auto invalid=drawing;invalid.left.halfWidth=10;
    check(!copy.authorGallery(invalid,true)&&saved(copy)==before,"invalid replacement is atomic");
    check(copy.authorGallery(drawing,true)&&copy.lab().tick()==0&&!copy.afterEtch()&&!copy.field(),"explicit fresh replacement clears prior trial incl field");
    Session dark;auto black=field;black.sourceWeight=0;
    authorAndProtect(dark,drawing,black,windows);
    check(dark.authorSequence(plan)&&dark.sequenceProgress().state==SequenceState::Blocked&&
         !dark.resumeSequence()&&!dark.afterEtch(),"dark field refuses to start actual work");
    dark=reloaded(dark);idle(dark);check(!dark.lab().tick()&&!dark.lab().ledger().emittedEtch,"dark control no work");
    std::cout<<"Virtual field-backed edited sequence QA PASS "<<n<<" checks | prep "<<goal0<<" cells/"<<prepTurns<<" turns | coat "<<goal1<<" cells/"<<filmTurns<<" turns | open pocket film "<<openFilm<<", capped "<<cap<<", enclosed "<<enclosed<<" unchanged\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL after "<<n<<" checks: "<<e.what()<<'\n';return 1;}}


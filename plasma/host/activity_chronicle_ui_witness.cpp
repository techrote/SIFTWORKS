// SPDX-License-Identifier: GPL-3.0-only
#include "app/activity_chronicle_view.hpp"
#include <iostream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void chk(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
bool has(const std::string& s,const std::string& q){return s.find(q)!=std::string::npos;}
std::string show(const Session& s,std::size_t n){
    auto before=bytes(s);
    auto t=activityChronicleText(processes::observeActivity(s),n);
    chk(before==bytes(s),"view changed bytes");return t;
}
template<class F> void refusal(F f){bool rejected=false;try{f();}catch(const std::runtime_error&){rejected=true;}chk(rejected,"expected refusal");}
}
int main(){try{
    Session s;auto t=show(s,1);
    chk(has(t,"ACTUAL committed entries: 0")&&has(t,"Page 1/1")&&has(t,"No committed spans"),"fresh");
    chk(s.select(Mode::ReferenceDeposit)&&s.knob(0,0),"choose only");
    chk(has(show(s,1),"CURRENT selection: Reference film (not executed history)"),"selection");
    for(int i=0;i<7;++i){
        chk(s.knob(0,i%2?60:0),"source switch");s.step();
    }
    auto c=processes::observeActivity(s);
    chk(c.spans.size()==7&&activityPageCount(c)==3,"7 spans 3 pages");
    const auto first=show(s,1),middle=show(s,2),last=show(s,3);
    chk(has(first,"[0,1) no emission")&&has(first,"[1,2) addition")&&has(first,"[2,3) no emission")&&!has(first,"[3,4)"),"first bounded");
    chk(has(middle,"[3,4) addition")&&has(middle,"[4,5) no emission")&&has(middle,"[5,6) addition")&&!has(middle,"[6,7)"),"middle bounded");
    chk(has(last,"[6,7) no emission")&&!has(last,"[5,6)")&&has(last,"Page 3/3"),"latest bounded");
    chk(s.select(Mode::CobraICP),"change selection only");
    auto changed=show(s,3);
    chk(has(changed,"CURRENT selection: Cobra ICP-RIE")&&has(changed,"[6,7) no emission"),"not relabelled");
    auto before=bytes(s);
    refusal([&]{show(s,0);});refusal([&]{show(s,4);});
    chk(before==bytes(s),"invalid page changed bytes");
    for(auto bad:{"","0","-1","+1","1x","1.0","9999999999999999999999999"})refusal([&]{parseActivityPage(bad);});
    chk(parseActivityPage("1")==1&&parseActivityPage("3")==3,"valid page parser");
    std::istringstream in(before);bool legacy=true;auto reopened=Session::load(in,legacy);
    chk(!legacy&&bytes(reopened)==before&&show(reopened,3)==changed,"exact saved and reopened page");
    Session mark;mark.sample(Sample::SealedMesa);mark.select(Mode::ReferenceEtch);mark.step();
    chk(mark.captureAfterEtch(),"capture");mark.select(Mode::ReferenceDeposit);mark.knob(0,0);mark.step();
    t=show(mark,1);chk(has(t,"After-etch bookmark: first 1")&&has(t,"[0,1) removal | captured prefix")&&has(t,"[1,2) no emission | after capture"),"actual bookmark");
    Session cycle;cycle.sample(Sample::Coating);cycle.select(Mode::ALD);cycle.step();
    t=show(cycle,1);chk(has(t,"Pending next surface phase:")&&has(t,"not credited as committed")&&has(t,"ACTUAL committed entries: 0"),"pending no credit");
    cycle.step();cycle.step();cycle.step();t=show(cycle,1);
    chk(has(t,"[0,1) completed surface commit")&&has(t,"No pending surface phase.")&&has(t,"separate A issued/activated:"),"atomic commit separate A");
    std::cout<<"Virtual activity presentation PASS "<<checks<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

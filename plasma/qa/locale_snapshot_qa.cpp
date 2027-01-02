// SPDX-License-Identifier: GPL-3.0-only
// Independent source-format qualification only. No nonzero modeled source,
// real equipment, process settings, calibration, or process-performance claims.
#include "app/session.hpp"
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
struct Grouped final : std::numpunct<char> {
    char do_thousands_sep() const override {return ',';}
    std::string do_grouping() const override {return "\3";}
};
struct LocaleRestore {
    std::locale previous=std::locale();
    ~LocaleRestore(){std::locale::global(previous);}
};
int gapCount=0, controls=0;
bool characterize=false;
void control(bool pass,const char* label){
    std::cout<<(pass?"PASS ":"FAIL ")<<label<<'\n';
    if(!pass)throw std::runtime_error(label);
    ++controls;
}
void expectation(bool pass,const char* label){
    std::cout<<(pass?"PASS ":"GAP ")<<label<<'\n';
    if(!pass)++gapCount;
}
template<class T> std::string save(const T& x,const std::locale& loc=std::locale::classic(),bool hex=false){
    std::ostringstream out;out.imbue(loc);
    if(hex)out<<std::hex<<std::boolalpha;
    x.save(out);return out.str();
}
bool sessionRoundtrip(const std::string& text,const std::locale& loc,const std::string& canonical){
    try {
        std::istringstream in(text);in.imbue(loc);bool legacy=false;
        auto s=Session::load(in,legacy);
        return !legacy&&save(s)==canonical;
    }catch(const std::exception&){return false;}
}
bool labRoundtrip(const std::string& text,const std::locale& loc,const std::string& canonical){
    try {
        std::istringstream in(text);in.imbue(loc);auto s=Lab::load(in);
        return save(s)==canonical;
    }catch(const std::exception&){return false;}
}
}
int main(int argc,char**argv)try{
    characterize=argc==2&&std::string(argv[1])=="--characterize";
    LocaleRestore restore;
    const auto classic=std::locale::classic();
    const std::locale grouped(classic,new Grouped);
    std::locale::global(classic);
    Session s;
    control(s.knob(0,0),"zero modeled source");
    const auto initial=s.lab().section();
    const auto stock=s.remaining();
    const auto delta=s.step();
    control(delta.emitted==0&&s.remaining()==stock&&s.lab().section()==initial&&s.lab().tick()==1,"actual zero-source step conserves entire specimen and stock");
    const int width=initial.width;
    control(width>2&&s.setRegions({{0,1},{1,width}}),"two ordinary metadata regions retained");
    const auto canonical=save(s);
    const auto raw=save(s.lab());
    control(sessionRoundtrip(canonical,classic,canonical),"classic wrapped snapshot exact roundtrip");
    control(labRoundtrip(raw,classic,raw),"classic raw snapshot exact roundtrip");
    control(!sessionRoundtrip(canonical+"unexpected tail",classic,canonical),"trailing invalid data rejected");
    auto local=save(s,grouped);
    auto localRaw=save(s.lab(),grouped);
    expectation(local==canonical,"wrapped save bytes independent of grouped numeric output stream locale");
    expectation(localRaw==raw,"raw save bytes independent of grouped numeric output stream locale");
    expectation(sessionRoundtrip(local,classic,canonical),"grouped-stream wrapped output reopens in classic locale");
    expectation(labRoundtrip(localRaw,classic,raw),"grouped-stream raw output reopens in classic locale");
    auto flags=save(s,classic,true);
    expectation(flags==canonical,"wrapped save ignores noncanonical inherited hex/boolalpha formatting flags");
    expectation(sessionRoundtrip(flags,classic,canonical),"wrapped save with noncanonical stream flags reopens identically");
    std::locale::global(grouped);
    expectation(sessionRoundtrip(canonical,grouped,canonical),"canonical wrapped snapshot reopens under grouped global locale");
    expectation(labRoundtrip(raw,grouped,raw),"canonical raw snapshot reopens under grouped global locale");
    std::locale::global(classic);
    // The data itself is unchanged by save/load attempts.
    control(save(s)==canonical&&s.lab().section()==initial&&s.remaining()==stock,"format QA does not mutate source session");
    s.reset();
    control(s.lab().tick()==0&&s.remaining()==stock&&s.lab().section()==initial&&s.lab().history().empty(),"ordinary reset restores zero-step data");
    std::cout<<"FORMAT QUALIFICATION "<<controls<<" controls; "<<gapCount<<" portability gaps\n";
    // Opt-in characterization never hides the reported gaps. Default is the
    // intended strict acceptance and will fail until repaired by format owner.
    return gapCount&&!characterize?2:0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}

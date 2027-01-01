// SPDX-License-Identifier: GPL-3.0-only
#include "app/picture_edge_inspection.hpp"
#include "app/fresh_picture_authoring.hpp"
#include <iostream>
#include <sstream>
using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
unsigned checks=0;
void chk(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
bool has(const std::string& s,const std::string& q){return s.find(q)!=std::string::npos;}
std::string state(const Session& s){std::ostringstream o;s.save(o);return o.str();}
std::string view(const Session& s){const auto b=state(s);auto v=pictureEdgeText(s);chk(state(s)==b,"inspection mutated saved trial");return v;}
}
int main(){try{
    Session s;s.sample(Sample::Coating);
    const auto f=view(s);
    chk(has(f,"viewing whole picture")&&s.regions().empty(),"whole fallback is not stored");
    chk(s.setRegions({{0,1},{2,4}}),"gapped windows");
    auto a=view(s);
    chk(has(a,"Window [0,1)")&&has(a,"Window [2,4)")&&!has(a,"Window [1,2)"),"exact windows");
    chk(has(a,"Horizontal (left -> right) | pairs 48")&&has(a,"Vertical (upper -> lower) | pairs 47"),"seam belongs to one anchor column");
    chk(has(a,"same ordered pair / new boundary / lost boundary / changed boundary / changed uniform"),"classes presented");
    chk(s.select(Mode::ALD),"choose virtual surface");
    s.step();auto pending=view(s);
    chk(has(pending,"ACTUAL committed entries: 0 | Pending surface: excluded"),"pending label only");
    auto normal=pending;normal.replace(normal.find("excluded"),8,"none");
    chk(normal==a,"pending colour counts unchanged");
    for(int i=0;i<3;++i)s.step();
    const auto completed=view(s);
    chk(has(completed,"ACTUAL committed entries: 1 | Pending surface: none")&&completed!=a,"real commit distinguished");
    chk(s.select(Mode::ReferenceDeposit),"select different operation");
    chk(view(s)==completed,"selection does not rewrite evidence");
    const auto saved=state(s);std::istringstream in(saved);bool legacy=true;
    auto restored=Session::load(in,legacy);
    chk(!legacy&&state(restored)==saved&&view(restored)==completed,"reopen exact");
    s.reset();const auto reset=view(s);chk(has(reset,"ACTUAL committed entries: 0 | Pending surface: none"),"reset provenance");
    std::cout<<"Picture edge UI PASS "<<checks<<" checks\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}

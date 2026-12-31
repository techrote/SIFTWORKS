// SPDX-License-Identifier: GPL-3.0-only
#include "../../app/session.hpp"
#include "../workflow_layouts.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
bool same(const std::vector<FeatureWindow>& a,const std::vector<FeatureWindow>& b){
    if(a.size()!=b.size())return false;
    for(unsigned i=0;i<a.size();++i)if(a[i].begin!=b[i].begin||a[i].end!=b[i].end)return false;
    return true;
}
std::string bytes(const Lab& lab){std::ostringstream o;lab.save(o);return o.str();}
void conservation(const Session& s){
    Counts removed{};
    std::uint64_t film=0;
    for(const auto& d:s.workflow()){
        for(unsigned i=0;i<material_count;++i)removed[i]+=d.removed[i];
        film+=d.newFilm;
    }
    check(removed==s.lab().ledger().removed,"all reference columns counted once");
    check(film==s.lab().ledger().acceptedFilm,"film grid census conserved");
}
void canonical(bool sealed) {
    Session s;s.sample(sealed?Sample::SealedMesa:Sample::Mesa);
    const auto& reference=s.lab().reference();
    auto layouts=referenceLayouts(reference);
    const auto before=bytes(s.lab());
    check(layouts.size()==(sealed?2u:3u),"sealed reference omits geometry-specific layout");
    check(same(layouts.front().windows,{{0,96}}),"whole reference");
    check(same(layouts[1].windows,{{0,32},{32,64},{64,96}}),"symmetric thirds");
    const auto selected=layouts.back();
    if(!sealed){
        check(selected.kind==WorkflowLayout::TwoVisibleBands,"two visible bands identified");
        check(same(selected.windows,{{0,30},{30,55},{55,96}}),"reference topology determines partition");
    }
    check(s.setRegions(selected.windows),"editable geometry preset accepted by canonical Session");
    check(bytes(s.lab())==before,"measurement selection never mutates Lab");
    check(s.select(Mode::ReferenceEtch),"reference toy operation");
    s.step();
    check(s.captureAfterEtch(),"actual checkpoint");
    check(s.select(Mode::ReferenceDeposit),"same specimen continuation");
    s.step();s.step();
    conservation(s);
    if(sealed) {
        check(s.lab().ledger().acceptedEtch==0,"sealed control retains substrate");
        for(auto d:s.workflow())for(auto f:d.interfaces)for(auto c:f)
            check(c.exposed==0&&c.coated==0,"no exposed or covered substrate");
    } else check(s.lab().ledger().acceptedEtch>0,"open example actually changes");
    auto evolved=bytes(s.lab());
    check(s.shiftRegionBoundary(selected.windows[0].end+1),"custom boundary edit");
    check(!same(s.regions(),selected.windows),"saved preset is not a mutable alias");
    check(bytes(s.lab())==evolved,"partition edit never changes evolved Lab");
    conservation(s);
    std::ostringstream out;s.save(out);std::istringstream in(out.str());
    bool legacy=true;auto loaded=Session::load(in,legacy);
    check(!legacy&&same(s.regions(),loaded.regions()),"edited windows survive round trip");
    check(bytes(loaded.lab())==evolved,"current virtual state survives round trip");
    check(same(referenceLayouts(loaded.lab().reference()).back().windows, selected.windows),
        "preset reconstructed only from immutable reference");
}
}
int main(){try{
    canonical(false);canonical(true);
    auto r=examples::layeredMesa().reference;
    r.cells[17*r.width+40]=Material::Empty;
    check(referenceLayouts(r).size()==2,"third opened band invalidates two-band suggestion");
    r=examples::layeredMesa().reference;
    r.cells[17*r.width+40]=Material::Film;
    check(referenceLayouts(r).size()==2,"film is not silently treated as a reference mask");
    r=Section{2,1,"narrow",std::vector<Material>(2,Material::Empty)};
    check(referenceLayouts(r).size()==1,"narrow reference omits thirds");
    bool rejected=false;try{(void)referenceLayouts(Section{});}catch(const std::invalid_argument&){rejected=true;}
    check(rejected,"invalid reference rejected");
    std::cout<<"Reference layout witness PASS "<<checks<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}

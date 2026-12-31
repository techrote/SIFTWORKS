// SPDX-License-Identifier: GPL-3.0-only
#include "../experiment_compare.hpp"
#include <iostream>
#include <stdexcept>
using namespace sift::plasma;
using namespace sift::plasma::app;
using namespace sift::plasma::processes;
namespace {
unsigned checks=0;
void chk(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Session reopen(const Session& s){const auto b=bytes(s);std::istringstream in(b);bool legacy=true;auto r=Session::load(in,legacy);chk(!legacy&&bytes(r)==b,"exact reopen");return r;}
void steps(Session& s,unsigned n){for(unsigned i=0;i<n;++i)s.step();}
EndpointComparison verify(const Session& a,const Session& b,const std::vector<FeatureWindow>& windows){
    auto x=bytes(a),y=bytes(b);
    auto c=compareEndpoints(a,b,windows),d=compareEndpoints(b,a,windows);
    chk(c.has_value()&&d.has_value(),"valid match");
    chk(bytes(a)==x&&bytes(b)==y,"comparison mutated a session");
    chk(c->left==d->right&&c->right==d->left,"swapped metadata");
    chk(c->left.committedEntries==a.lab().tick()&&c->right.committedEntries==b.lab().tick(),"actual committed counts");
    const auto& l=a.lab().section();const auto& r=b.lab().section();const auto& ref=a.lab().reference();
    chk(c->severityAvailable==!ref.damage.empty(),"severity availability");
    for(std::size_t k=0;k<windows.size();++k){
        const auto& o=c->regions[k];const auto& t=d->regions[k];const auto w=windows[k];
        chk(o.window.begin==w.begin&&o.window.end==w.end,"shared editable interval");
        Counts left{},right{};std::uint64_t different=0,severity=0;
        for(int iy=0;iy<ref.height;++iy)for(int ix=w.begin;ix<w.end;++ix){
            ++left[static_cast<unsigned>(l.at(ix,iy))];++right[static_cast<unsigned>(r.at(ix,iy))];
            different+=l.at(ix,iy)!=r.at(ix,iy);
            severity+=l.damageAt(ix,iy)!=r.damageAt(ix,iy);
        }
        chk(o.cells==static_cast<unsigned>((w.end-w.begin)*ref.height),"area");
        chk(o.cells==o.neitherChanged+o.leftOnly+o.rightOnly+o.bothAgreeChanged+o.bothDiverge,"exhaustive partition");
        chk(different==o.leftOnly+o.rightOnly+o.bothDiverge,"endpoint material mismatch partition");
        chk(o.leftOnly==t.rightOnly&&o.rightOnly==t.leftOnly&&o.bothDiverge==t.bothDiverge&&o.bothAgreeChanged==t.bothAgreeChanged,"swap symmetry");
        chk(severity==o.severityDifferent,"actual severity mismatch");
        for(unsigned i=0;i<material_count;++i){
            std::uint64_t ls=0,rs=0;
            for(unsigned j=0;j<material_count;++j){ls+=o.transitions[i][j];rs+=o.transitions[j][i];chk(o.transitions[i][j]==t.transitions[j][i],"transition transpose");}
            chk(ls==left[i]&&rs==right[i],"independent regional occupancy");
        }
    }
    return *c;
}
}
int main(){try{
    Session a;a.sample(Sample::SiCDamaged);auto b=reopen(a);
    const int w=a.lab().section().width;const std::vector<FeatureWindow> windows{{0,w/3},{w/2,w}};
    auto fresh=verify(a,b,windows);
    chk(fresh.regions[0].neitherChanged==fresh.regions[0].cells,"fresh endpoints identical");
    chk(a.select(Mode::PolishSelective)&&b.select(Mode::PolishOrdinary),"virtual comparison choices");
    chk(a.setRegions({{0,w}})&&b.setRegions({{1,w}}),"independent saved region selections");
    steps(a,5);steps(b,5);
    auto divergent=verify(a,b,windows);
    std::uint64_t diff=0;for(auto& row:divergent.regions)diff+=row.leftOnly+row.rightOnly+row.bothDiverge;
    chk(diff>0,"independent virtual endpoints diverge");
    auto ar=reopen(a),br=reopen(b);auto reopened=verify(ar,br,windows);
    chk(reopened.regions[0].transitions==divergent.regions[0].transitions,"saved comparison reproduced");
    auto duplicate=verify(a,ar,windows);
    chk(duplicate.regions[0].leftOnly==0&&duplicate.regions[0].rightOnly==0&&duplicate.regions[0].bothDiverge==0,"same saved endpoint identical");
    Session foreign;foreign.sample(Sample::SiCClean);chk(!compareEndpoints(a,foreign,windows),"different severity reference refused");
    chk(!compareEndpoints(a,b,std::vector<FeatureWindow>{{0,w},{w-1,w}}),"overlap refused");
    chk(!compareEndpoints(a,b,std::vector<FeatureWindow>{{0,w+1}}),"overflow refused");
    chk(!compareEndpoints(a,b,std::vector<FeatureWindow>{}),"empty interval set refused");
    Session c;c.sample(Sample::Coating);auto d=reopen(c);
    chk(c.select(Mode::ALD),"cycle choice");c.step();
    auto pending=verify(c,d,{{0,c.lab().section().width}});
    chk(pending.left.pendingSurface&&!pending.right.pendingSurface&&pending.regions[0].neitherChanged==pending.regions[0].cells,"pending activity is not committed material");
    steps(c,3);auto done=verify(c,d,{{0,c.lab().section().width}});
    chk(!done.left.pendingSurface&&done.regions[0].leftOnly>0,"committed state distinct from no-op control");
    Session m;auto n=reopen(m);chk(n.editMaskColumn(0),"edit fresh mask");
    chk(!compareEndpoints(m,n,std::vector<FeatureWindow>{{0,m.lab().section().width}}),"altered same-size reference refused");
    std::cout<<"Virtual endpoint comparison PASS "<<checks<<" checks; divergent cells "<<diff<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}

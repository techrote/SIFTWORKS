// SPDX-License-Identifier: GPL-3.0-only
#include "../picture_triptych_view.hpp"
#include <iostream>
#include <cstdlib>
#include <set>
using namespace sift::plasma;
using namespace sift::plasma::processes;
static unsigned checks=0;
static void check(bool b,const char* s){++checks;if(!b){std::cerr<<"FAIL: "<<s<<'\n';std::exit(1);}}
int main(){
    Section a{32,16,"Triptych palette",{}},b=a,c=a;
    for(unsigned i=0;i<material_count;++i)for(unsigned j=0;j<material_count;++j)
    for(unsigned k=0;k<material_count;++k){a.cells.push_back(Material(i));b.cells.push_back(Material(j));c.cells.push_back(Material(k));}
    a.damage.assign(a.cells.size(),0);b.damage.assign(b.cells.size(),0);c.damage.assign(c.cells.size(),0);
    const auto savedA=a,savedB=b,savedC=c;
    const std::array<FeatureWindow,3> windows{{{0,5},{9,24},{27,32}}};
    auto out=pictureTriptych(a,b,c,windows);
    check(bool(out),"valid exhaustive atlas");
    check(out->kinds.size()==512&&out->width==32&&out->height==16,"atlas dimensions");
    TriptychCounts expected{},clipped[3]{};
    for(std::size_t i=0;i<a.cells.size();++i){
        // Independent partition by cardinality and complete colour sequence.
        const std::set<Material> distinct{a.cells[i],b.cells[i],c.cells[i]};
        unsigned k=0;
        if(distinct.size()==3)k=4;
        else if(distinct.size()==2){
            if(a.cells[i]==c.cells[i])k=3;
            else if(b.cells[i]==c.cells[i])k=1;
            else k=2;
        }
        check(unsigned(out->kinds[i])==k,"classification");
        ++expected[k];const int x=int(i%32);
        for(unsigned j=0;j<3;++j)if(x>=windows[j].begin&&x<windows[j].end)++clipped[j][k];
    }
    check(expected==TriptychCounts{8,56,56,56,336},"closed form counts");
    check(out->total==expected,"whole picture census including gaps");
    for(unsigned j=0;j<3;++j)check(out->regions[j].counts==clipped[j],"window census");
    auto reversed=pictureTriptych(c,b,a,windows);
    check(bool(reversed),"reverse valid");
    for(std::size_t i=0;i<512;++i){
        unsigned k=unsigned(out->kinds[i]);if(k==1)k=2;else if(k==2)k=1;
        check(unsigned(reversed->kinds[i])==k,"reversal swaps early and late only");
    }
    check(a==savedA&&b==savedB&&c==savedC,"no mutation");
    check(!pictureTriptych(a,b,c,{}),"empty selection rejected");
    for(const auto bad:std::array<FeatureWindow,4>{{{-1,2},{0,0},{0,33},{9,3}}}){
        const std::array ws{bad};check(!pictureTriptych(a,b,c,ws),"bad window");
    }
    const std::array overlap{FeatureWindow{0,12},FeatureWindow{11,20}};
    check(!pictureTriptych(a,b,c,overlap),"overlap rejected");
    auto wrong=c;wrong.specimen="Other";
    check(!pictureTriptych(a,b,wrong,windows),"different specimen");
    wrong=c;wrong.width=16;wrong.height=32;
    check(!pictureTriptych(a,b,wrong,windows),"same count different shape");
    wrong=c;wrong.cells.back()=Material::Count;
    check(!pictureTriptych(a,b,wrong,windows),"invalid palette");
    wrong=c;wrong.damage.pop_back();
    check(!pictureTriptych(a,b,wrong,windows),"invalid plane");
    Section big{512,512,"Large",std::vector<Material>(512*512,Material::Empty)};
    auto middle=big;middle.cells[0]=Material::Film;middle.cells.back()=Material::Mask;
    const std::array full{FeatureWindow{0,512}};
    auto large=pictureTriptych(big,middle,big,full);
    check(bool(large)&&large->total==TriptychCounts{262142,0,0,2,0},"maximum grid, corners returned");
    std::cout<<"Virtual picture triptych PASS: "<<checks<<" independent checks\n";
}

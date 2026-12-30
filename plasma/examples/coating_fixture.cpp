// SPDX-License-Identifier: GPL-3.0-only
#include "coating_fixture.hpp"
#include <stdexcept>
namespace sift::plasma::examples {
Section coatingTopography(){
    Section s{72,48,"GaN grooves and enclosed void (illustrative)",std::vector<Material>(72*48,Material::Empty)};
    for(int y=12;y<s.height;++y)for(int x=0;x<s.width;++x)
        s.cells[y*s.width+x]=Material::GaN;
    // One narrow deep groove and one wide shallow groove; sealed void is
    // separate and contains no access path from the top.
    for(int y=12;y<32;++y)for(int x=12;x<22;++x)s.cells[y*s.width+x]=Material::Empty;
    for(int y=12;y<23;++y)for(int x=40;x<58;++x)s.cells[y*s.width+x]=Material::Empty;
    for(int y=36;y<42;++y)for(int x=28;x<36;++x)s.cells[y*s.width+x]=Material::Empty;
    return s;
}
FilmRegions measureCoating(const Section& start,const Section& current){
    if(!start.valid()||!current.valid()||start.width!=72||start.height!=48||
       start.width!=current.width||start.height!=current.height||start.specimen!=current.specimen)
        throw std::invalid_argument("coating fixture");
    FilmRegions m;
    for(int y=0;y<start.height;++y)for(int x=0;x<start.width;++x){
        if(start.at(x,y)!=Material::Empty){if(current.at(x,y)!=start.at(x,y))throw std::invalid_argument("substrate changed");continue;}
        if(current.at(x,y)==Material::Empty)continue;
        if(current.at(x,y)!=Material::Film)throw std::invalid_argument("not coating");
        ++m.total;
        if(y<12)++m.upper;
        else if((x>=12&&x<22&&y>=30&&y<32)||(x>=40&&x<58&&y>=21&&y<23))++m.floor;
        else if((x>=12&&x<22&&y<30)||(x>=40&&x<58&&y<21))++m.wall;
        else if(x>=28&&x<36&&y>=36&&y<42)++m.enclosed;
    }
    return m;
}
}

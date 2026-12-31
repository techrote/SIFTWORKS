// SPDX-License-Identifier: GPL-3.0-only
#include "beam_fixture.hpp"
namespace sift::plasma::examples {
Section beamFacet(){
    Section s{24,20,"Abstract masked InP terrace",std::vector<Material>(24*20,Material::Empty)};
    for(int y=12;y<20;++y)for(int x=2;x<22;++x)s.cells[y*24+x]=Material::InP;
    for(int y=9;y<12;++y)for(int x=8;x<16;++x)s.cells[y*24+x]=Material::InP;
    for(int x=8;x<16;++x)s.cells[8*24+x]=Material::Mask;
    s.damage.assign(s.cells.size(),0);
    s.damage[12*24+3]=17;
    return s;
}
}

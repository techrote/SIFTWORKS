// SPDX-License-Identifier: GPL-3.0-only
#include "nanogrowth_fixture.hpp"
namespace sift::plasma::examples {
NanoFixture patternedNanoFixture(){
    Section s{64,40,"Illustrative patterned ZnO growth on GaN",std::vector<Material>(64*40,Material::Empty)};
    for(int y=27;y<s.height;++y)for(int x=0;x<s.width;++x)
        s.cells[y*s.width+x]=Material::GaN;
    // Enclosed cavity with a nominal seed on its floor. No top access.
    for(int y=30;y<36;++y)for(int x=39;x<48;++x)s.cells[y*s.width+x]=Material::Empty;
    // An intentionally unseeded portion sits beside the exposed seed stripe.
    return {std::move(s),{{8,27},{20,27},{34,27},{54,27},{43,36}}};
}
}

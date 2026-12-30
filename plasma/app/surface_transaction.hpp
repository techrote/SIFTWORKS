// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "processes/deposition.hpp"
#include <stdexcept>
namespace sift::plasma::app {
// A pending cycle is bound to an exact live Lab revision, not merely equal geometry.
class SurfaceTransaction {
    Lab::Revision revision_;
    processes::SurfaceCycle cycle_;
public:
    SurfaceTransaction(const Lab& lab, unsigned reachA, unsigned reachB)
        :revision_(lab.revision()),cycle_(lab.section(),reachA,reachB,lab.surfaceRemainingA(),lab.filmRemaining()){}
    const processes::SurfaceCycle& cycle()const{return cycle_;}
    void doseEnd(std::uint64_t n){cycle_.dose(n);cycle_.endDose();}
    void purge(){cycle_.purge();}
    Delta commit(Lab& lab)const{
        return lab.commitSurface(revision_,cycle_.start(),cycle_.proposedFilmCells(),
            cycle_.ledgerA().emitted,cycle_.ledgerA().accepted,cycle_.ledgerB().emitted);
    }
};
}

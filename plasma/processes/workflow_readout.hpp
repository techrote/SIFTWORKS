// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <span>

namespace sift::plasma::processes {
// A fixed, nonoverlapping interval of specimen columns; use [0,width) for
// whole-section measurements. Coordinates and face counts are grid units only.
struct FeatureWindow { int begin=0,end=0; };
// Counts of distinct face incidences, not film cells or physical thickness.
struct FaceCoverage {
    std::uint64_t exposed=0, coated=0;
    bool operator==(const FaceCoverage&) const=default;
};
enum class FaceDirection : unsigned { Up, Side, Down, Count };
using MaterialInterfaces=std::array<FaceCoverage,static_cast<unsigned>(FaceDirection::Count)>;
// Normalized stored severity (not calibrated depth or chemistry). 0 is clean,
// 1..85, 86..170, 171..255 form three nonzero bins. Face counts can exceed
// cell counts; a coated damaged face is covered, not healed.
struct SeverityCensus {
    bool measured=false; // false denotes absent aligned severity plane
    std::uint64_t initialCells=0, removedCells=0, remainingCells=0;
    std::uint64_t initialSum=0, removedSum=0, remainingSum=0;
    std::array<std::uint64_t,4> retainedBins{};
    std::array<MaterialInterfaces,4> faceBins{}; // by severity of retained substrate cell
    bool operator==(const SeverityCensus&) const=default;
};
// Coordinate provenance across the three exact grids; not a thickness or a
// calibrated measure. Original access is classified across the entire grid.
struct FilmOrigins {
    std::uint64_t removedStillEmpty=0, removedRefilled=0;
    std::uint64_t originalOpenFilm=0, originalEnclosedFilm=0;
    std::uint64_t originalEnclosedOpened=0, newlyOpenedFilm=0;
    bool operator==(const FilmOrigins&) const=default;
};
// Void-picture access across three committed snapshots. Orthogonal Empty
// paths are labelled from the top image edge over the entire picture; windows
// count coordinates but never clip connectivity. This is NOT physical porosity.
struct VoidAccessCensus {
    std::uint64_t beforeOpen=0, beforeEnclosed=0;
    std::uint64_t afterPrepOpen=0, afterPrepEnclosed=0;
    std::uint64_t finalOpen=0, finalEnclosed=0;
    std::uint64_t openFilled=0, enclosedFilled=0;
    // Empty coordinates that remained Empty but lost top access after coating.
    std::uint64_t closedByCoating=0;
    // Disjoint subcounts of closedByCoating; originally open is the remainder.
    std::uint64_t openedThenClosed=0, removedThenClosed=0;
    bool operator==(const VoidAccessCensus&) const=default;
};
struct WorkflowReadout {
    FeatureWindow window;
    Counts removed{}, present{};
    std::uint64_t newFilm=0, unreachableFilm=0;
    unsigned columnsWithSubstrate=0, deepestRemovedCell=0;
    // Face counted by its retained substrate column/material; the adjacent
    // Film cell can belong to a neighbouring region.
    std::array<MaterialInterfaces,material_count> interfaces{};
    SeverityCensus severity{};
    FilmOrigins origins{};
    VoidAccessCensus voidAccess{};
};
// Capture real before-etch, after-etch, after-coat checkpoints of one specimen.
// Reject incompatible or non-monotone stages. The denominator is a retained
// non-Mask/non-Film solid face touching top-connected Empty in the etched
// checkpoint. Film contact must be orthogonal at that exact face coordinate.
std::vector<WorkflowReadout> measureWorkflow(const Section& before,
    const Section& etched,const Section& coated,std::span<const FeatureWindow> windows);
} // namespace sift::plasma::processes

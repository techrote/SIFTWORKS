// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <array>
#include <vector>

namespace sift::plasma::examples {
struct Opening { int begin=0, end=0; }; // [begin,end), numerical columns
struct MesaFixture {
    Section reference;
    int surfaceY=0, barrierBottomY=0;
    std::array<Opening,2> openings{};
    bool sealed=false;
};
MesaFixture layeredMesa(bool sealed=false);
struct FeatureMetrics {
    Opening opening;
    unsigned exposedDepthSum=0; // sum contiguous empty cells from original surface in exposed columns
    unsigned deepestRecess=0;
    unsigned clearedBarrierColumns=0;
    // Largest contiguous originally-solid -> empty span in the feature's
    // assigned nonoverlapping region at each depth. Not a fitted sidewall angle.
    std::vector<unsigned> largestRemovedSpanByDepth;
};
struct MesaMetrics {
    Counts present{}, removed{};
    unsigned maskChanged=0;
    unsigned underMaskRemoved=0;
    std::array<FeatureMetrics,2> features{};
};
// Pure measurement of actual discrete state. Geometrical removal statistics
// need an etch-only sample, since the fixture is not a deposited-film tracker.
MesaMetrics measureMesa(const MesaFixture& f, const Section& current);
} // namespace sift::plasma::examples

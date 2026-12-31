// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "workflow_readout.hpp"

namespace sift::plasma::processes {
// Saved Session windows remain the source of truth. These presets are only
// editable measurement partitions of an illustrative reference section.
// No operation, virtual knob, material law or equipment parameter is set.
enum class WorkflowLayout { Whole, EqualThirds, TwoVisibleBands };
struct RegionLayoutPreset {
    WorkflowLayout kind;
    const char* name;
    std::vector<FeatureWindow> windows;
};
// Invalid sections throw. Geometry-specific presets are absent when their
// expected reference topology does not exist, rather than guessing a split.
std::vector<RegionLayoutPreset> referenceLayouts(const Section& reference);
} // namespace sift::plasma::processes

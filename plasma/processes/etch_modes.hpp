// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <optional>
#include <span>
#include <string_view>

namespace sift::plasma::processes {

// Tool identity and control topology only; no real dimensions or machine I/O.
enum class EtchMode : unsigned { CobraICP, CapacitiveRIE, CapacitivePE };
enum class SourceTopology : unsigned { InductiveAboveWafer, CapacitiveParallelPlate };
enum class WaferDrive : unsigned { IndependentBias, CoupledLowerElectrode, UpperElectrodeOnly };
struct EtchTool {
    EtchMode mode;
    std::string_view name;
    SourceTopology topology;
    WaferDrive drive;
    std::string_view driveLabel;
    bool independentBias;
};
const EtchTool& tool(EtchMode mode);
// Abstract display coordinates in a 100-by-100 chamber sketch, not physical
// dimensions, engineering drawings or electric fields. DriveRole indicates
// which virtual operator proxy belongs to a semantic component.
enum class ChamberRole : unsigned {
    Envelope, InductiveRegion, UpperPlate, GasDistributor, Wafer,
    LowerPlate, Exhaust, ObservationPlane
};
enum class DriveRole : unsigned { Passive, Source, IndependentBias, CoupledDrive };
struct ChamberElement {
    ChamberRole role;
    DriveRole drive;
    std::string_view label;
    unsigned x,y,width,height;
};
std::span<const ChamberElement> schematic(EtchMode mode);
struct EtchKnobs {
    unsigned sourceDrive = 70;  // normalized; packet supply for ICP, coupled drive for RIE/PE
    std::optional<unsigned> independentBias = 75; // ICP only; absent for capacitive modes
    unsigned dispersion = 20;   // normalized angular spreading proxy, not pressure
    bool operator==(const EtchKnobs&) const = default;
};
EtchKnobs defaultKnobs(EtchMode mode);
struct EtchPlan {
    EtchMode mode;
    Controls controls; // effective controls persisted in Lab history
    SourceProfile profile; // effective per-step virtual transport/surface response
};
// Throws for invalid controls or an incompatible bias knob. Preserves distinct
// physical-control topology rather than accepting a fictitious independent knob.
EtchPlan planEtch(EtchMode mode, const EtchKnobs& knobs);
// Uses the existing mutable specimen, exact RNG, stock, and history. No reset.
Delta stepEtch(Lab& lab, EtchMode mode, const EtchKnobs& knobs);
} // namespace sift::plasma::processes

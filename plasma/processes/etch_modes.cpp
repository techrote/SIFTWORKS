// SPDX-License-Identifier: GPL-3.0-only
#include "etch_modes.hpp"
#include <array>
#include <stdexcept>

namespace sift::plasma::processes {
namespace {
constexpr std::array<EtchTool, 3> tools{{
    {EtchMode::CobraICP,"Cobra-inspired ICP-RIE",SourceTopology::InductiveAboveWafer,
     WaferDrive::IndependentBias,"Inductive source",true},
    {EtchMode::CapacitiveRIE,"PlasmaPro-inspired RIE",SourceTopology::CapacitiveParallelPlate,
     WaferDrive::CoupledLowerElectrode,"Coupled discharge",false},
    {EtchMode::CapacitivePE,"PlasmaPro-inspired PE",SourceTopology::CapacitiveParallelPlate,
     WaferDrive::UpperElectrodeOnly,"Upper electrode discharge",false}
}};
// Original stylized cutaway positions in diagram units. Draw the actual
// active source/bias proxy in the UI from these semantic role associations.
constexpr std::array<ChamberElement,7> icpDiagram{{
    {ChamberRole::Envelope,DriveRole::Passive,"Illustrative chamber",10,19,80,72},
    {ChamberRole::InductiveRegion,DriveRole::Source,"Upper inductive source",30,4,40,27},
    {ChamberRole::GasDistributor,DriveRole::Passive,"Supply",16,33,68,4},
    {ChamberRole::ObservationPlane,DriveRole::Passive,"Feature flux proxy",22,52,56,2},
    {ChamberRole::Wafer,DriveRole::Passive,"Specimen",27,68,46,3},
    {ChamberRole::LowerPlate,DriveRole::IndependentBias,"Separate substrate bias",21,72,58,11},
    {ChamberRole::Exhaust,DriveRole::Passive,"Sink",77,82,12,7}
}};
constexpr std::array<ChamberElement,7> rieDiagram{{
    {ChamberRole::Envelope,DriveRole::Passive,"Illustrative chamber",10,14,80,77},
    {ChamberRole::UpperPlate,DriveRole::Passive,"Upper plate",21,24,58,9},
    {ChamberRole::GasDistributor,DriveRole::Passive,"Supply",26,35,48,3},
    {ChamberRole::ObservationPlane,DriveRole::Passive,"Feature flux proxy",22,52,56,2},
    {ChamberRole::Wafer,DriveRole::Passive,"Specimen",27,68,46,3},
    {ChamberRole::LowerPlate,DriveRole::CoupledDrive,"Coupled source / wafer drive",21,72,58,11},
    {ChamberRole::Exhaust,DriveRole::Passive,"Sink",77,82,12,7}
}};
constexpr std::array<ChamberElement,7> peDiagram{{
    {ChamberRole::Envelope,DriveRole::Passive,"Illustrative chamber",10,14,80,77},
    {ChamberRole::UpperPlate,DriveRole::CoupledDrive,"Upper electrode discharge",21,24,58,9},
    {ChamberRole::GasDistributor,DriveRole::Passive,"Supply",26,35,48,3},
    {ChamberRole::ObservationPlane,DriveRole::Passive,"Feature flux proxy",22,52,56,2},
    {ChamberRole::Wafer,DriveRole::Passive,"Specimen",27,68,46,3},
    {ChamberRole::LowerPlate,DriveRole::Passive,"Wafer support",21,72,58,11},
    {ChamberRole::Exhaust,DriveRole::Passive,"Sink",77,82,12,7}
}};
// Arbitrary dimensionless educational coefficients; NOT semiconductor recipe/yield data.
// Consistent across all three configurations to isolate topology-dependent changes.
constexpr std::array<unsigned,material_count> broad{0,44,0,20,18,46,16,42};
constexpr std::array<unsigned,material_count> directed{0,80,0,40,38,82,43,65};
unsigned lerp(unsigned low,unsigned high,unsigned p) { return (low*(100-p)+high*p+50)/100; }
}
const EtchTool& tool(EtchMode mode) {
    const auto i=static_cast<unsigned>(mode);
    if(i>=tools.size()) throw std::invalid_argument("unknown virtual etch tool");
    return tools[i];
}
std::span<const ChamberElement> schematic(EtchMode mode) {
    switch(mode) {
        case EtchMode::CobraICP:return icpDiagram;
        case EtchMode::CapacitiveRIE:return rieDiagram;
        case EtchMode::CapacitivePE:return peDiagram;
        default:throw std::invalid_argument("unknown virtual etch tool");
    }
}
EtchKnobs defaultKnobs(EtchMode mode) {
    EtchKnobs k;
    if(!tool(mode).independentBias) k.independentBias.reset();
    return k;
}
EtchPlan planEtch(EtchMode mode,const EtchKnobs& k) {
    const auto& t=tool(mode);
    if(k.sourceDrive>100 || k.dispersion>100 || bool(k.independentBias)!=t.independentBias ||
        (k.independentBias && *k.independentBias>100))
        throw std::invalid_argument("out of range or incompatible virtual etch control");
    SourceProfile p;
    // Common illustrative full-drive sampling budget. Lab scales it once by
    // Controls::source; sourceDrive is NOT multiplied here a second time.
    p.packetsPerStep=180;
    p.tilt=0;
    unsigned bias=0;
    switch(mode) {
      case EtchMode::CobraICP:
        bias=*k.independentBias;
        // Independent energy/focusing proxy; changing source alone leaves
        // this angular law and per-packet acceptance invariant.
        p.directFraction=8+92*bias/100;
        p.directSpread=18*(100-bias)/100+55*k.dispersion/100;
        p.neutralSpread=65+35*k.dispersion/100;
        break;
      case EtchMode::CapacitiveRIE:
        // Single lower-electrode discharge proxy couples supply,
        // focusing and effective acceptance.
        bias=k.sourceDrive;
        p.directFraction=20+65*bias/100;
        p.directSpread=8+45*k.dispersion/100+(100-bias)/5;
        p.neutralSpread=75+25*k.dispersion/100;
        break;
      case EtchMode::CapacitivePE:
        // Upper-electrode configuration: no independent wafer acceleration
        // proxy. Residual directed paths do not imply calibrated ion flux.
        p.directFraction=5;
        p.directSpread=45+50*k.dispersion/100;
        p.neutralSpread=85+15*k.dispersion/100;
        break;
      default: throw std::invalid_argument("unknown virtual etch tool");
    }
    const unsigned surfaceWeight=(p.directFraction*bias+50)/100;
    for(unsigned i=0;i<material_count;++i) p.etchYield[i]=lerp(broad[i],directed[i],surfaceWeight);
    // Stage B only defines etch process modes, not deposition chemistry.
    p.depositYield=0;
    Controls c{Operation::Etch,k.sourceDrive,bias,k.dispersion};
    if(!p.valid() || !c.valid()) throw std::logic_error("invalid generated etch plan");
    return {mode,c,p};
}
Delta stepEtch(Lab& lab,EtchMode mode,const EtchKnobs& k) {
    const auto plan=planEtch(mode,k);
    if(!lab.setControls(plan.controls)) throw std::logic_error("invalid planned controls");
    return lab.step(plan.profile);
}
} // namespace sift::plasma::processes

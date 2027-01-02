// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "workflow_experiments.hpp"

namespace sift::plasma::examples {
// Independent coating-only virtual comparison, not an equipment recipe.
// Selection is a UI choice, whereas committed surface markers are evidence.
enum class CoatingHistory { None, RayFilm, SurfaceCycle, MixedFilm, Inapplicable };
struct CoatingObservation {
    app::Mode selected;
    CoatingHistory history=CoatingHistory::None;
    std::optional<processes::SurfacePhase> pending;
    std::uint64_t rayEntries=0, cycles=0, doseAIssued=0, doseAActivated=0,
        doseBIssued=0, rayIssued=0, acceptedFilm=0;
    std::vector<processes::WorkflowReadout> regions;
};
inline bool coatingExample(const Section& reference){
    return recognizeGallery(reference).has_value()||editedMesaGeometry(reference)||exactReferenceGeometry(reference,coatingTopography());
}
inline std::optional<CoatingObservation> observeCoating(const app::Session& session){
    using H=CoatingHistory;
    auto& lab=session.lab();
    if(!coatingExample(lab.reference())||session.afterEtch())return std::nullopt;
    CoatingObservation out{};out.selected=session.mode();
    for(const auto& e:lab.history()){
        if(e.controls.operation!=Operation::Deposit||e.nanoShape||e.beamState||e.delta.etched){
            out.history=H::Inapplicable;return out;
        }
        if(e.surfaceCommit){++out.cycles;out.doseAIssued+=e.emittedA;out.doseAActivated+=e.activatedA;out.doseBIssued+=e.delta.emitted;}
        else if(e.delta.emitted){++out.rayEntries;out.rayIssued+=e.delta.emitted;}
    }
    out.acceptedFilm=lab.ledger().acceptedFilm;
    out.history=out.cycles?(out.rayEntries?H::MixedFilm:H::SurfaceCycle):(out.rayEntries?H::RayFilm:H::None);
    if(session.pendingSurface())out.pending=session.surfacePhase();
    auto regions=session.regions();
    if(regions.empty())regions.push_back({0,lab.reference().width});
    // Same reference twice denotes NO intervening removal, not a captured etch.
    out.regions=processes::measureWorkflow(lab.reference(),lab.reference(),lab.section(),regions);
    return out;
}
} // namespace sift::plasma::examples

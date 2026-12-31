// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "examples/coating_experiment.hpp"
#include "app/workflow_report.hpp"

namespace sift::plasma::app {
// This readout is shared by native application and CLI, and never writes Session.
inline const char* coatingHistoryName(examples::CoatingHistory h){
    using H=examples::CoatingHistory;
    switch(h){
    case H::None:return "none";
    case H::RayFilm:return "ray film";
    case H::SurfaceCycle:return "completed surface cycles";
    case H::MixedFilm:return "mixed ray film and completed surface cycles";
    default:return "inapplicable";
    }
}
inline std::string coatingObservationText(const Session& s){
    std::ostringstream o;
    o<<"COATING OBSERVATION | virtual grid cells and face incidences, not thickness or tool settings";
    const auto v=examples::observeCoating(s);
    if(!v){o<<"\nUnavailable: requires coating or mesa reference, without an after-etch checkpoint.";return o.str();}
    o<<"\nCURRENT selection: "<<shortName(v->selected)<<" (not executed history)"
      <<"\nACTUAL committed history: "<<coatingHistoryName(v->history);
    if(v->history==examples::CoatingHistory::Inapplicable){
        o<<"\nCoating-only comparison refused: retained history includes another kind of operation.";
        return o.str();
    }
    o<<"\nRay entries / completed cycles: "<<v->rayEntries<<" / "<<v->cycles
      <<"\nRay issued / completed A issued / A activated / B issued: "
      <<v->rayIssued<<" / "<<v->doseAIssued<<" / "<<v->doseAActivated<<" / "<<v->doseBIssued
      <<"\nCommitted accepted film cells (whole trial): "<<v->acceptedFilm;
    if(v->pending)o<<"\nPending next phase: "<<surfacePhaseName(*v->pending)<<" (not credited as committed)";
    else o<<"\nNo pending phase.";
    o<<"\nCurrent measurement windows; exposed-face denominator: original top-connected substrate faces."
      <<"\nCoated/exposed up, side, down; mask film can exist with zero substrate coverage.";
    for(const auto& r:v->regions){
        processes::MaterialInterfaces f{};
        for(const auto& m:r.interfaces)for(unsigned d=0;d<3;++d){
            f[d].coated+=m[d].coated;f[d].exposed+=m[d].exposed;
        }
        o<<"\n["<<r.window.begin<<","<<r.window.end<<") film "<<r.newFilm
          <<" | inaccessible "<<r.unreachableFilm<<" | coated/exposed "<<coverage(f);
    }
    return o.str();
}
} // namespace sift::plasma::app

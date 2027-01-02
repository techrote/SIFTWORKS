// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../app/session.hpp"

namespace sift::plasma::examples {
// A read-only catalogue of manual, dimensionless virtual observations.  It
// supplies mode choices, not physical operating values, automatic actions,
// sample replacement, measurement partitions or a saved process recipe.
enum class ExperimentFamily { MaskedMesa, InPRidge, SiCPreparation, LayerGallery };
enum class ExperimentStage { ChoosePreparation, ObserveRemoval, Bookmark, ChooseCoating, ObserveCoverage, ReviewExisting, Unavailable };
struct ExperimentChoice {
    app::Mode preparation, coating;
};
struct ExperimentTemplate {
    ExperimentFamily family;
    const char* name;
    std::vector<app::Mode> preparationChoices, coatingChoices;
    ExperimentChoice suggested;
    const char* comparison;
    const char* provenance;
    bool sealed;
};
inline bool exactReferenceGeometry(const Section& a,const Section& b) {
    return a.width==b.width&&a.height==b.height&&a.cells==b.cells&&a.damage==b.damage;
}
// Permit a custom Mesa mask, but never infer identity from the display name.
inline bool editedMesaGeometry(const Section& a) {
    auto b=layeredMesa().reference;
    if(a.width!=b.width||a.height!=b.height||a.cells.size()!=b.cells.size()||a.damage!=b.damage)return false;
    for(int y=0;y<b.height;++y)for(int x=0;x<b.width;++x) {
        auto m=a.at(x,y);
        if(y==17){if(m!=Material::Mask&&m!=Material::Empty)return false;}
        else if(m!=b.at(x,y))return false;
    }
    return true;
}
inline std::optional<ExperimentTemplate> experimentTemplate(const Section& ref) {
    using M=app::Mode;
    const std::vector<M> coat{M::ReferenceDeposit,M::PECVD,M::ICPCVD};
    if(auto drawing=recognizeGallery(ref)){
        // Report the authored cap states, never infer actual coverage from
        // them. The centre contains the fixed enclosed comparison pocket.
        const char* comparison=drawing->left.open?(drawing->right.open?
            "Reference: both bays open; centre pocket enclosed. Compare actual retained interfaces in the three gallery regions.":
            "Reference: left bay open, right bay capped; centre pocket enclosed. Compare actual retained interfaces in all three regions."):
            (drawing->right.open?
            "Reference: left bay capped, right bay open; centre pocket enclosed. Compare actual retained interfaces in all three regions.":
            "Reference: both bays capped; centre pocket enclosed. Keep this as a no-access reference; inspect actual results.");
        return ExperimentTemplate{ExperimentFamily::LayerGallery,"Layer gallery: stepped bays and enclosed control",
            {M::ReferenceEtch,M::CobraICP,M::CapacitiveRIE,M::CapacitivePE},coat,{M::ReferenceEtch,M::ReferenceDeposit},
            comparison,"layerGallery; geometry-exact edited reference; workflow_readout",!drawing->left.open&&!drawing->right.open};
    }
    if(editedMesaGeometry(ref)){
        bool sealed=true;for(int x=0;x<ref.width;++x)sealed&=ref.at(x,17)==Material::Mask;
        return ExperimentTemplate{ExperimentFamily::MaskedMesa,"Masked mesa: removal and coverage",
            {M::ReferenceEtch,M::CobraICP,M::CapacitiveRIE,M::CapacitivePE},coat,{M::ReferenceEtch,M::PECVD},
            "Compare actual removed material and covered/exposed interfaces using retained checkpoint; keep occluded control separate.",
            "layeredMesa; editable mask row only; workflow_readout",sealed};
    }
    if(exactReferenceGeometry(ref,inpRidge()))
        return ExperimentTemplate{ExperimentFamily::InPRidge,"Ridge: removal and coverage",
            {M::ReferenceEtch,M::CobraICP,M::CapacitiveRIE,M::CapacitivePE},coat,{M::ReferenceEtch,M::ICPCVD},
            "Compare actual grid removal and face incidences, with equal accepted cell counts where appropriate.",
            "inpRidge; workflow_readout",false};
    for(bool damaged:{false,true})for(bool sealed:{false,true}) {
        if(!exactReferenceGeometry(ref,canonicalSiC(damaged,sealed)))continue;
        return ExperimentTemplate{ExperimentFamily::SiCPreparation,"Stored severity: ordinary vs selective preparation",
            {M::PolishOrdinary,M::PolishSelective},coat,{M::PolishSelective,M::PECVD},
            "Compare independent arms at matched accepted removal; covered severity is not healed; sealed and clean controls.",
            "canonicalSiC; sic_workflow_witness; workflow_readout severity census",sealed};
    }
    return std::nullopt;
}
inline bool supportsChoice(const ExperimentTemplate& t, ExperimentChoice choice){
    return std::find(t.preparationChoices.begin(),t.preparationChoices.end(),choice.preparation)!=t.preparationChoices.end()
        &&std::find(t.coatingChoices.begin(),t.coatingChoices.end(),choice.coating)!=t.coatingChoices.end();
}
// Assist UI/CLI in showing the next *manual* action. The current Session is
// authoritative; never select a mode or reset/repartition automatically. A
// resumed session is an existing experiment, not proof it followed a plan.
inline ExperimentStage experimentStage(const app::Session& session,ExperimentChoice choice) {
    const auto t=experimentTemplate(session.lab().reference());
    using S=ExperimentStage;
    if(!t||!supportsChoice(*t,choice)||session.pendingSurface()||
       (session.field()&&(!app::fieldMode(choice.preparation)||!app::fieldMode(choice.coating))))return S::Unavailable;
    if(session.afterEtch()){
        if(session.mode()==choice.coating)
            return session.lab().ledger().emittedFilm?S::ReviewExisting:S::ObserveCoverage;
        if(session.mode()==choice.preparation&&!session.lab().ledger().emittedFilm)return S::ChooseCoating;
        return S::ReviewExisting;
    }
    if(session.lab().tick()==0)
        return session.mode()==choice.preparation?S::ObserveRemoval:S::ChoosePreparation;
    if(session.mode()!=choice.preparation||session.lab().ledger().emittedFilm)return S::ReviewExisting;
    if(std::any_of(session.lab().history().begin(),session.lab().history().end(),
         [](const auto& e){return e.controls.operation!=Operation::Etch;}))return S::ReviewExisting;
    return S::Bookmark;
}
} // namespace sift::plasma::examples

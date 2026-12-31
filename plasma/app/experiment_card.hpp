// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "examples/workflow_experiments.hpp"
#include <sstream>

namespace sift::plasma::app {
// View-local plan, not part of the saved Session. Neither inspecting nor changing
// this choice selects a mode, changes knobs, advances time or changes regions.
using CardChoice=examples::ExperimentChoice;
struct CardPlan {
    std::optional<CardChoice> choice;
    void clear(){choice.reset();}
    CardChoice resolve(const examples::ExperimentTemplate& t)const{
        return choice&&examples::supportsChoice(t,*choice)?*choice:t.suggested;
    }
    bool set(const Session& s,unsigned preparation,unsigned coating){
        const auto t=examples::experimentTemplate(s.lab().reference());
        if(!t||preparation>=t->preparationChoices.size()||coating>=t->coatingChoices.size())return false;
        choice=CardChoice{t->preparationChoices[preparation],t->coatingChoices[coating]};
        return true;
    }
};
inline const char* advisoryStage(examples::ExperimentStage s){
    using E=examples::ExperimentStage;
    switch(s){
    case E::ChoosePreparation:return "Consider choosing preparation with the normal mode controls";
    case E::ObserveRemoval:return "Observe actual removal using the normal trial controls";
    case E::Bookmark:return "Inspect checkpoint availability; bookmark is not proof of removal";
    case E::ChooseCoating:return "Consider choosing coating with the normal mode controls";
    case E::ObserveCoverage:return "Observe actual coverage using the normal trial controls";
    case E::ReviewExisting:return "Review existing history; selected modes may not have run";
    default:return "Unavailable for this session state or field";
    }
}
struct CardHistory {
    unsigned removalTurns=0, filmTurns=0, zeroChangeTurns=0;
    bool variedRemovalProfiles=false,variedFilmProfiles=false;
};
inline CardHistory cardHistory(const Session& s){
    CardHistory h;std::optional<SourceProfile> etch,film;
    for(const auto& e:s.lab().history()){
        if(!e.delta.etched&&!e.delta.deposited)++h.zeroChangeTurns;
        if(e.controls.operation==Operation::Etch){
            ++h.removalTurns;
            if(!etch)etch=e.profile;else if(*etch!=e.profile)h.variedRemovalProfiles=true;
        }else{
            ++h.filmTurns;
            if(!film)film=e.profile;else if(*film!=e.profile)h.variedFilmProfiles=true;
        }
    }
    return h;
}
inline std::string experimentCardText(const Session& s,const CardPlan& plan){
    std::ostringstream o;
    auto t=examples::experimentTemplate(s.lab().reference());
    if(!t)return "No experiment card for this reference. Existing trial retained.";
    const auto choice=plan.resolve(*t);const auto h=cardHistory(s);
    auto ledger=s.lab().ledger();
    o<<t->name<<"\nVirtual observation only; no equipment settings.\n"
     <<"PLAN (view only): "<<shortName(choice.preparation)<<" / "<<shortName(choice.coating)
     <<"\nCURRENT mode selection: "<<shortName(s.mode())<<" (not executed history)"
     <<"\nSuggested manual action: "<<advisoryStage(examples::experimentStage(s,choice))
     <<"\n\nACTUAL retained history: removal turns "<<h.removalTurns<<"; film turns "<<h.filmTurns
     <<"; zero-change turns "<<h.zeroChangeTurns
     <<"\nAccepted cells: removed "<<ledger.acceptedEtch<<"; film "<<ledger.acceptedFilm
     <<"; emitted removal/film "<<ledger.emittedEtch<<"/"<<ledger.emittedFilm
     <<"\nProfiles varied in removal/film history: "<<(h.variedRemovalProfiles?"yes":"no")<<"/"<<(h.variedFilmProfiles?"yes":"no")
     <<" (profile variation is not mode identity)"
     <<"\nHistory stores executed controls/profiles, not proof of the card's named modes.";
    if(const auto* cp=s.afterEtch())o<<"\nFrozen checkpoint: step "<<cp->tick()<<"; accepted removal "<<cp->ledger().acceptedEtch;
    else o<<"\nNo frozen checkpoint.";
    if(t->sealed)o<<"\nSealed comparison reference; do not treat a zero-change turn as completion.";
    o<<"\n\n"<<t->comparison<<"\nReference: "<<t->provenance;
    return o.str();
}
}

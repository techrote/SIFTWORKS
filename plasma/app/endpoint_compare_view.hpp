// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "processes/experiment_compare.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace sift::plasma::app {
inline Session loadEndpoint(const std::filesystem::path& path){
    std::ifstream f(path,std::ios::binary);
    if(!f)throw std::runtime_error("Cannot open saved experiment");
    bool legacy=false;
    return Session::load(f,legacy);
}
inline processes::EndpointComparison requireEndpointComparison(const Session& left,const Session& right,
        std::span<const processes::FeatureWindow> windows){
    if(left.lab().reference()!=right.lab().reference())
        throw std::runtime_error("Comparison refused: saved references differ (including label, mask or severity)");
    auto result=processes::compareEndpoints(left,right,windows);
    if(!result)throw std::runtime_error("Comparison refused: use 1..3 ordered nonoverlapping column intervals within the shared reference");
    return std::move(*result);
}
struct EndpointRequest {
    std::filesystem::path left,right;
    std::vector<processes::FeatureWindow> windows;
};
inline EndpointRequest parseEndpointRequest(std::istream& in){
    EndpointRequest req;std::string left,right;
    const auto fail=[](){throw std::runtime_error("compare-saves LEFT RIGHT BEGIN END [BEGIN END ...]; quote paths containing spaces");};
    // Preserve backslashes in portable Windows paths instead of treating them as escapes.
    if(!(in>>std::quoted(left,'"','\0')>>std::quoted(right,'"','\0'))||left.empty()||right.empty())fail();
    while(in>>std::ws&&!in.eof()){
        processes::FeatureWindow w;
        if(!(in>>w.begin>>w.end)||req.windows.size()==3)fail();
        req.windows.push_back(w);
    }
    if(req.windows.empty())fail();
    req.left=left;req.right=right;return req;
}
inline std::string endpointRegionText(const processes::EndpointComparison& c,std::size_t index){
    if(index>=c.regions.size())throw std::runtime_error("Comparison region out of range");
    const auto& r=c.regions[index];
    constexpr const char* labels[]={"Empty","InP","Mask","Film","SiC","GaN","AlGaN","Si"};
    static_assert(std::size(labels)==material_count);
    std::ostringstream o;
    o<<"VIRTUAL SAVED EXPERIMENT COMPARISON | endpoints only, not timing or quality\n"
     <<"Left committed entries: "<<c.left.committedEntries<<" | surface: "<<(c.left.pendingSurface?"PENDING (uncommitted)":"no pending")<<"\n"
     <<"Right committed entries: "<<c.right.committedEntries<<" | surface: "<<(c.right.pendingSurface?"PENDING (uncommitted)":"no pending")<<"\n"
     <<"Region "<<index+1<<"/"<<c.regions.size()<<" columns ["<<r.window.begin<<","<<r.window.end<<") | cells "<<r.cells<<"\n"
     <<"Neither changed: "<<r.neitherChanged<<" | Left only: "<<r.leftOnly<<" | Right only: "<<r.rightOnly<<"\n"
     <<"Both agree changed: "<<r.bothAgreeChanged<<" | Both diverge: "<<r.bothDiverge<<"\n";
    if(c.severityAvailable)o<<"Stored severity differs at "<<r.severityDifferent<<" cells (independent of material).\n";
    else o<<"Stored severity unavailable in shared reference.\n";
    o<<"Material transitions (left -> right; nonzero counts including unchanged):\n";
    for(unsigned i=0;i<material_count;++i){
        bool first=true;
        for(unsigned j=0;j<material_count;++j)if(r.transitions[i][j]){
            if(first){o<<labels[i]<<" ->";first=false;}
            o<<" "<<labels[j]<<":"<<r.transitions[i][j];
        }
        if(!first)o<<"\n";
    }
    o<<"The common reference and explicit windows are shared; gaps are excluded.\nSaved window selections and active experiment are unchanged.";
    return o.str();
}
} // namespace sift::plasma::app

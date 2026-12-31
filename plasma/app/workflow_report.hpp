// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/session.hpp"
#include <ostream>
#include <sstream>
#include <string_view>

namespace sift::plasma::app {
inline constexpr unsigned allWorkflowMaterials=0, workflowDamage=material_count;
inline constexpr unsigned workflowDetailCount=workflowDamage+1;
inline constexpr std::array<std::string_view,material_count> workflowMaterials{
    "Empty","InP","Protected mask","Film","SiC","GaN","AlGaN","Si"};
inline constexpr std::array<std::string_view,4> severityLabels{"0","1-85","86-170","171-255"};
inline constexpr std::array<std::string_view,3> directionLabels{"up","side","down"};
inline std::string_view workflowDetailName(unsigned detail){
    return detail==allWorkflowMaterials?"All materials":detail==workflowDamage?"Stored severity":workflowMaterials.at(detail);
}
inline std::string coverage(const processes::MaterialInterfaces& f){
    std::ostringstream o;
    for(unsigned d=0;d<3;++d)o<<(d?" ":"")<<f[d].coated<<"/"<<f[d].exposed;
    return o.str();
}
// Both console and displayed region rows use the actual same computed result.
inline std::string workflowLine(const processes::WorkflowReadout& r,unsigned detail){
    std::ostringstream o;
    o<<"["<<r.window.begin<<","<<r.window.end<<") "<<workflowDetailName(detail)<<" | ";
    if(detail==workflowDamage){
        const auto& s=r.severity;
        if(!s.measured){o<<"Severity unavailable: no aligned substrate plane";return o.str();}
        processes::MaterialInterfaces f{};
        for(unsigned b=1;b<4;++b)for(unsigned d=0;d<3;++d){
            f[d].exposed+=s.faceBins[b][d].exposed;f[d].coated+=s.faceBins[b][d].coated;
        }
        o<<"damaged cells "<<s.initialCells<<" -> "<<s.remainingCells<<" | severity "<<s.initialSum<<" -> "<<s.remainingSum
          <<" | damaged coated/exposed up/side/down "<<coverage(f)<<" (coverage, not healing)";
    }else if(detail==allWorkflowMaterials){
        processes::MaterialInterfaces f{};std::uint64_t count=0;
        for(unsigned m=0;m<material_count;++m){count+=r.removed[m];for(unsigned d=0;d<3;++d){
            f[d].coated+=r.interfaces[m][d].coated;f[d].exposed+=r.interfaces[m][d].exposed;}}
        o<<"removed "<<count<<" | film "<<r.newFilm<<" | inaccessible "<<r.unreachableFilm<<" | deepest "<<r.deepestRemovedCell
          <<" | coated/exposed up/side/down "<<coverage(f);
    }else{
        o<<"removed "<<r.removed.at(detail)<<" | live cells "<<r.present.at(detail)
          <<" | coated/exposed up/side/down "<<coverage(r.interfaces.at(detail));
    }
    return o.str();
}
// Long-form CSV: explicit scope/metric/direction and one numeric value per row.
// Coordinates, cells, face incidences and stored severity are dimensionless.
// A missing severity plane is signalled; zero severity is not substituted.
inline void writeWorkflowReport(const Session& s,std::ostream& out){
    if(!s.afterEtch())throw std::logic_error("Freeze after etch before exporting a workflow report");
    const auto rows=s.workflow();
    out<<"checkpoint_tick,live_tick,region_begin,region_end,scope,id,label,metric,direction,value\n";
    for(const auto& r:rows){
        auto emit=[&](std::string_view scope,unsigned id,std::string_view label,std::string_view metric,std::string_view direction,std::uint64_t value){
            out<<s.afterEtch()->tick()<<','<<s.lab().tick()<<','<<r.window.begin<<','<<r.window.end<<','
               <<scope<<','<<id<<','<<label<<','<<metric<<','<<direction<<','<<value<<'\n';
        };
        auto region=[&](std::string_view metric,std::uint64_t value){emit("region",0,"region",metric,"none",value);};
        region("new_film_cells",r.newFilm);region("inaccessible_film_cells",r.unreachableFilm);
        region("columns_with_substrate",r.columnsWithSubstrate);region("deepest_removed_cell",r.deepestRemovedCell);
        region("severity_measured",r.severity.measured?1:0);
        for(unsigned m=0;m<material_count;++m){
            auto label=workflowMaterials[m];
            emit("material",m,label,"removed_cells","none",r.removed[m]);
            emit("material",m,label,"live_cells","none",r.present[m]);
            for(unsigned d=0;d<3;++d){
                emit("material",m,label,"exposed_faces",directionLabels[d],r.interfaces[m][d].exposed);
                emit("material",m,label,"coated_faces",directionLabels[d],r.interfaces[m][d].coated);
            }
        }
        if(r.severity.measured){
            auto& a=r.severity;
            region("initial_damaged_cells",a.initialCells);region("removed_damaged_cells",a.removedCells);
            region("remaining_damaged_cells",a.remainingCells);region("initial_severity_sum",a.initialSum);
            region("removed_severity_sum",a.removedSum);region("remaining_severity_sum",a.remainingSum);
            for(unsigned b=0;b<4;++b){
                emit("severity_bin",b,severityLabels[b],"retained_substrate_cells","none",a.retainedBins[b]);
                for(unsigned d=0;d<3;++d){
                    emit("severity_bin",b,severityLabels[b],"exposed_faces",directionLabels[d],a.faceBins[b][d].exposed);
                    emit("severity_bin",b,severityLabels[b],"coated_faces",directionLabels[d],a.faceBins[b][d].coated);
                }
            }
        }
    }
    if(!out)throw std::runtime_error("workflow report write failed");
}
} // namespace sift::plasma::app

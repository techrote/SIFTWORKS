// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "processes/picture_edge_view.hpp"
#include <sstream>
#include <stdexcept>

namespace sift::plasma::app {
// One shared read-only presentation for the native dialog and console.
// This counts colour adjacency in a fictional pixel grid, not physical interfaces.
inline const char* pictureColourName(unsigned i){
    static constexpr const char* names[]{"Empty","InP","Mask","Film","SiC","GaN","AlGaN","Si"};
    return names[i];
}
inline std::string pictureEdgeText(const Session& s){
    auto windows=s.regions();
    const bool fallback=windows.empty();
    if(fallback)windows.push_back({0,s.lab().section().width});
    const auto view=processes::observePictureEdges(s,windows);
    if(!view)throw std::runtime_error("Picture edge census refused: incompatible picture or windows.");
    std::ostringstream out;
    out<<"VIRTUAL PICTURE EDGE CENSUS - ordered grid colour pairs, not physical measurements"
       <<"\nACTUAL committed entries: "<<view->committedEntries
       <<" | Pending surface: "<<(view->pendingSurface?"excluded":"none")
       <<"\nOriginal reference -> committed live picture; chosen controls are not history."
       <<"\n"<<(fallback?"No stored windows: viewing whole picture without changing them.":"Active measurement windows, unchanged.")
       <<"\nAn internal horizontal pair belongs to its left column; vertical to its upper cell."
       <<"\nRight-side seam edges remain counted; no outside-picture edges.";
    for(const auto& region:view->regions){
        out<<"\n\nWindow ["<<region.window.begin<<","<<region.window.end<<")";
        for(unsigned dir=0;dir<processes::pictureEdgeDirections;++dir){
            const auto& e=region.directions[dir];
            std::uint64_t total=0,before=0,after=0;
            for(unsigned a=0;a<material_count;++a)for(unsigned b=0;b<material_count;++b){
                total+=e.before[a][b];
                if(a!=b){before+=e.before[a][b];after+=e.after[a][b];}
            }
            out<<"\n"<<(dir==0?"Horizontal (left -> right)":"Vertical (upper -> lower)")
               <<" | pairs "<<total<<" | unlike-colour original / live "<<before<<" / "<<after
               <<"\n same ordered pair / new boundary / lost boundary / changed boundary / changed uniform: "
               <<e.transitions[0]<<" / "<<e.transitions[1]<<" / "<<e.transitions[2]<<" / "<<e.transitions[3]<<" / "<<e.transitions[4]
               <<"\n Original -> Live counts for each observed ordered colour pair:";
            if(!total)out<<" none";
            for(unsigned a=0;a<material_count;++a)for(unsigned b=0;b<material_count;++b)
                if(e.before[a][b]||e.after[a][b])out<<"\n  "<<pictureColourName(a)<<" -> "<<pictureColourName(b)
                    <<": "<<e.before[a][b]<<" -> "<<e.after[a][b];
        }
    }
    return out.str();
}
} // namespace sift::plasma::app

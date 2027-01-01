// SPDX-License-Identifier: GPL-3.0-only
#include "workflow_readout.hpp"
#include <algorithm>
#include <queue>
#include <stdexcept>

namespace sift::plasma::processes {
namespace {
constexpr unsigned id(Material m){return static_cast<unsigned>(m);}
bool substrate(Material m){return m!=Material::Empty&&m!=Material::Mask&&m!=Material::Film;}
constexpr std::array<int,4> dx={0,-1,1,0},dy={-1,0,0,1};
bool compatible(const Section& a,const Section& b){
    return a.valid()&&b.valid()&&a.width==b.width&&a.height==b.height&&a.specimen==b.specimen
        &&a.damage.empty()==b.damage.empty();
}
std::vector<bool> openFromTop(const Section& s){
    std::vector<bool> seen(s.cells.size());std::queue<std::size_t> q;
    auto add=[&](int x,int y){
        const auto j=std::size_t(y)*s.width+x;
        if(!seen[j]&&s.cells[j]==Material::Empty){seen[j]=true;q.push(j);}
    };
    for(int x=0;x<s.width;++x)add(x,0);
    while(!q.empty()){
        const auto j=q.front();q.pop();
        const int x=int(j%s.width),y=int(j/s.width);
        for(unsigned d=0;d<4;++d)if(s.inside(x+dx[d],y+dy[d]))add(x+dx[d],y+dy[d]);
    }
    return seen;
}
}
std::vector<WorkflowReadout> measureWorkflow(const Section& before,
    const Section& etched,const Section& coated,std::span<const FeatureWindow> windows){
    if(!compatible(before,etched)||!compatible(etched,coated)||windows.empty())
        throw std::invalid_argument("incompatible workflow checkpoints");
    int end=0;
    for(const auto& w:windows){
        if(w.begin<end||w.end<=w.begin||w.end>before.width)
            throw std::invalid_argument("invalid or overlapping workflow windows");
        end=w.end;
    }
    // A coating checkpoint is invalid if material or severity at any retained
    // site was altered. Checking the whole sample prevents out-of-window edits
    // from making a misleading region readout.
    for(std::size_t j=0;j<before.cells.size();++j){
        const auto a=before.cells[j],b=etched.cells[j],c=coated.cells[j];
        if((a!=b&&(b!=Material::Empty||a==Material::Mask)) ||
            (b!=c&&(b!=Material::Empty||c!=Material::Film)))
            throw std::invalid_argument("workflow is not etch-only then coat-only");
        if(!before.damage.empty()&&(etched.damage[j]!=(b==Material::Empty?0:before.damage[j])
            ||coated.damage[j]!=etched.damage[j]))
            throw std::invalid_argument("workflow changed retained severity");
    }
    const auto accessible=openFromTop(etched);
    const auto originalAccess=openFromTop(before);
    const auto finalAccess=openFromTop(coated);
    std::vector<WorkflowReadout> result;result.reserve(windows.size());
    for(const auto& w:windows){
        WorkflowReadout r;r.window=w;r.severity.measured=!before.damage.empty();
        for(int x=w.begin;x<w.end;++x){
            int first=-1;bool retained=false;
            for(int y=0;y<before.height;++y){
                const auto j=std::size_t(y)*before.width+x;
                const auto a=before.cells[j],b=etched.cells[j],c=coated.cells[j];
                ++r.present[id(c)];
                auto& v=r.voidAccess;
                if(a==Material::Empty){
                    if(originalAccess[j])++v.beforeOpen;else ++v.beforeEnclosed;
                }
                if(b==Material::Empty){
                    if(accessible[j])++v.afterPrepOpen;else ++v.afterPrepEnclosed;
                    if(c==Material::Film){
                        if(accessible[j])++v.openFilled;else ++v.enclosedFilled;
                    }
                }
                if(c==Material::Empty){
                    if(finalAccess[j])++v.finalOpen;else ++v.finalEnclosed;
                    if(accessible[j]&&!finalAccess[j]){
                        ++v.closedByCoating;
                        if(a!=Material::Empty)++v.removedThenClosed;
                        else if(!originalAccess[j])++v.openedThenClosed;
                    }
                }
                const unsigned severity=r.severity.measured?before.damage[j]:0;
                const unsigned bin=severity==0?0:1+(severity-1)/85;
                if(r.severity.measured&&substrate(a)){
                    if(severity){
                        ++r.severity.initialCells;r.severity.initialSum+=severity;
                        if(a!=b){++r.severity.removedCells;r.severity.removedSum+=severity;}
                        else {++r.severity.remainingCells;r.severity.remainingSum+=severity;}
                    }
                    if(a==b)++r.severity.retainedBins[bin];
                }
                if(substrate(a)&&first<0)first=y;
                if(a!=b){
                    if(c==Material::Film)++r.origins.removedRefilled;
                    else ++r.origins.removedStillEmpty;
                    ++r.removed[id(a)];
                    if(substrate(a))r.deepestRemovedCell=std::max(r.deepestRemovedCell,unsigned(y-first+1));
                }
                if(a==Material::Empty&&!originalAccess[j]&&accessible[j])
                    ++r.origins.originalEnclosedOpened;
                if(b!=c){
                    if(a==Material::Empty){
                        if(originalAccess[j])++r.origins.originalOpenFilm;
                        else {
                            ++r.origins.originalEnclosedFilm;
                            if(accessible[j])++r.origins.newlyOpenedFilm;
                        }
                    }
                    ++r.newFilm;if(!accessible[j])++r.unreachableFilm;
                }
                if(!substrate(b))continue;
                retained=true;
                for(unsigned d=0;d<4;++d){
                    const int nx=x+dx[d],ny=y+dy[d];
                    if(!etched.inside(nx,ny))continue;
                    const auto n=std::size_t(ny)*before.width+nx;
                    if(!accessible[n])continue;
                    const auto direction=d==0?FaceDirection::Up:d==3?FaceDirection::Down:FaceDirection::Side;
                    auto& count=r.interfaces[id(b)][static_cast<unsigned>(direction)];
                    ++count.exposed;
                    if(coated.cells[n]==Material::Film)++count.coated;
                    if(r.severity.measured){
                        auto& faces=r.severity.faceBins[bin][static_cast<unsigned>(direction)];
                        ++faces.exposed;
                        if(coated.cells[n]==Material::Film)++faces.coated;
                    }
                }
            }
            if(retained)++r.columnsWithSubstrate;
        }
        result.push_back(r);
    }
    return result;
}
}

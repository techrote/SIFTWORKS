// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/region_layout.hpp"
#include "processes/film_patch_view.hpp"

namespace sift::plasma::app {
// Read-only fictional picture inspection. Neither the cache nor selection is
// persisted, and no action changes the model, virtual history or field.
class FilmPatchInspection {
public:
    bool enabled()const{return enabled_;}
    void toggle(){enabled_=!enabled_;selection_.reset();}
    std::uint64_t builds()const{return builds_;}
    const processes::FilmPatchView* view(const Session& s){
        if(!enabled_)return nullptr;
        const auto key=s.lab().revision();
        auto regions=s.regions();
        if(regions.empty())regions.push_back({0,s.lab().section().width});
        if(!key_||key_!=key||!sameWindows(regions_,regions)){
            auto next=processes::observeFilmPatches(s,regions);
            if(key_!=key)selection_.reset(); // IDs belong to one committed picture
            value_=std::move(next);key_=key;regions_=std::move(regions);++builds_;
        }
        // A pending surface transaction can start/drop without replacing the
        // committed picture. Refresh this label, not the segmentation.
        if(value_)value_->pendingSurface=s.pendingSurface()!=nullptr;
        return value_?&*value_:nullptr;
    }
    static std::optional<std::size_t> pixelCell(const processes::FilmPatchView& v,
        int left,int top,int width,int height,int x,int y){
        const auto dx=std::int64_t(x)-left,dy=std::int64_t(y)-top;
        if(width<=0||height<=0||v.width<=0||v.height<=0||dx<0||dy<0||dx>=width||dy>=height)return std::nullopt;
        return std::size_t(dy*v.height/height)*v.width+std::size_t(dx*v.width/width);
    }
    static const processes::FilmPatch* patchAt(const processes::FilmPatchView& v,std::size_t cell){
        if(cell>=v.labels.size())return nullptr;
        const auto id=v.labels[cell];
        return id&&id<=v.patches.size()?&v.patches[id-1]:nullptr;
    }
    bool selectPixel(const Session& s,int left,int top,int width,int height,int x,int y){
        const auto* v=view(s);if(!v)return false;
        const auto cell=pixelCell(*v,left,top,width,height,x,y);if(!cell)return false;
        if(patchAt(*v,*cell))selection_=*cell;else selection_.reset();
        return true;
    }
    const processes::FilmPatch* selected(const processes::FilmPatchView& v)const{
        return selection_?patchAt(v,*selection_):nullptr;
    }
    static std::string describe(const processes::FilmPatchView& v,const processes::FilmPatch& p){
        std::string windows;
        for(std::size_t i=0;i<v.regions.size();++i){
            const auto& ids=v.regions[i].patchIds;
            if(std::find(ids.begin(),ids.end(),p.id)!=ids.end()){
                if(!windows.empty())windows+=",";
                windows+=std::to_string(i+1);
            }
        }
        return "Picture patch "+std::to_string(p.id)+": "+std::to_string(p.cells)+" Film pixels; "+
            std::to_string(p.alsoInReference)+" same-colour original coordinates; window "+(windows.empty()?"none":windows)+".";
    }
private:
    bool enabled_=false;
    std::uint64_t builds_=0;
    Lab::Revision key_;
    std::vector<processes::FeatureWindow> regions_;
    std::optional<processes::FilmPatchView> value_;
    std::optional<std::size_t> selection_;
};
} // namespace sift::plasma::app

// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/region_layout.hpp"
#include "processes/picture_change_rectangles.hpp"
#include "processes/picture_change_components.hpp"

namespace sift::plasma::app {
// Read-only endpoint colour comparison; no inference about a process path.
enum class PictureChangeClass : std::uint8_t { Unchanged, Removed, Added, Replaced };
class PictureChangeInspection {
public:
    bool enabled()const{return enabled_;}
    void toggle(){enabled_=!enabled_;}
    void disable(){enabled_=false;}
    std::uint64_t builds()const{return builds_;}
    const processes::PictureChangeView* view(const Session& s){
        if(!enabled_)return nullptr;
        const auto key=s.lab().revision();
        auto windows=s.regions();
        if(windows.empty())windows.push_back({0,s.lab().section().width});
        if(!key_||key_!=key||!sameWindows(windows_,windows)){
            value_=processes::observePictureChanges(s,windows);
            groups_=processes::observePictureChangeComponents(s,windows);
            visibleGroups_=0;
            if(groups_){
                std::vector<bool> seen(groups_->components.size()+1);
                for(const auto& region:groups_->regions)for(auto id:region.componentIds){
                    if(id>0&&id<seen.size()&&!seen[id]){seen[id]=true;++visibleGroups_;}
                }
            }
            key_=key;windows_=std::move(windows);++builds_;
            cells_.clear();counts_={};
            if(value_){
                cells_.resize(std::size_t(value_->width)*value_->height);
                for(const auto& band:value_->regions)for(const auto& r:band.rectangles){
                    const auto cls=r.after==Material::Empty?PictureChangeClass::Removed:
                        r.before==Material::Empty?PictureChangeClass::Added:PictureChangeClass::Replaced;
                    for(int y=r.top;y<r.bottom;++y)for(int x=r.left;x<r.right;++x){
                        cells_[std::size_t(y)*value_->width+x]=cls;
                        ++counts_[unsigned(cls)];
                    }
                }
            }
        }
        if(value_)value_->pendingSurface=s.pendingSurface()!=nullptr;
        if(groups_)groups_->pendingSurface=s.pendingSurface()!=nullptr;
        return value_?&*value_:nullptr;
    }
    PictureChangeClass classification(std::size_t i)const{
        return i<cells_.size()?cells_[i]:PictureChangeClass::Unchanged;
    }
    std::size_t visibleGroups()const{return enabled_&&groups_?visibleGroups_:0;}
    const processes::PictureChangeComponent* groupAt(int x,int y)const{
        if(!enabled_||!groups_||x<0||y<0||x>=groups_->width||y>=groups_->height)return nullptr;
        if(!std::any_of(windows_.begin(),windows_.end(),[&](auto w){return x>=w.begin&&x<w.end;}))return nullptr;
        const auto id=groups_->labels[std::size_t(y)*groups_->width+x];
        return id&&id<=groups_->components.size()?&groups_->components[id-1]:nullptr;
    }
    std::string summary()const{
        if(!value_)return {};
        return "Committed: red removed "+std::to_string(counts_[1])+
            " | cyan added "+std::to_string(counts_[2])+" | gold replaced "+std::to_string(counts_[3])+
            " | groups in windows "+std::to_string(visibleGroups())+
            (value_->pendingSurface?" | pending excluded":"");
    }
    std::string detail(const Section& ref,const Section& now,int x,int y)const{
        if(!value_||x<0||y<0||x>=value_->width||y>=value_->height)return {};
        auto pos="("+std::to_string(x)+","+std::to_string(y)+")";
        const bool inside=std::any_of(windows_.begin(),windows_.end(),[&](auto w){return x>=w.begin&&x<w.end;});
        if(!inside)return "Live "+pos+" | outside measurement windows";
        static constexpr const char* names[]={"Empty","InP","Mask","Film","SiC","GaN","AlGaN","Si"};
        std::string text="Original -> live "+pos+": "+names[unsigned(ref.at(x,y))]+" -> "+names[unsigned(now.at(x,y))];
        if(const auto* group=groupAt(x,y)){
            text+=" | snapshot group #"+std::to_string(group->id)+" (whole: +"+
                std::to_string(group->counts.additions)+" -"+std::to_string(group->counts.removals)+
                " replaced "+std::to_string(group->counts.replacements)+")";
        }
        if(value_->pendingSurface)text+=" | pending excluded";
        return text;
    }
private:
    bool enabled_=false;
    std::uint64_t builds_=0;
    Lab::Revision key_;
    std::vector<processes::FeatureWindow> windows_;
    std::optional<processes::PictureChangeView> value_;
    std::optional<processes::PictureChangeComponents> groups_;
    std::size_t visibleGroups_=0;
    std::vector<PictureChangeClass> cells_;
    std::array<std::uint64_t,4> counts_{};
};
} // namespace sift::plasma::app

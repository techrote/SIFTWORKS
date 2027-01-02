// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/virtual_authoring.hpp"
#include "processes/paired_picture_view.hpp"

namespace sift::plasma::app {
// Explicit picture-coordinate comparison. It is not a material, process,
// calibration or equipment view, and no choices are persisted in Session.
struct PairPlan {
    processes::FeatureWindow left,right;
    processes::PairOrientation orientation=processes::PairOrientation::Forward;
};
inline bool validPairPlan(const PairPlan& p,int width){
    return width>=2&&p.left.begin>=0&&p.left.end>p.left.begin&&
        p.left.end<=p.right.begin&&p.right.end>p.right.begin&&p.right.end<=width&&
        p.left.end-p.left.begin==p.right.end-p.right.begin&&
        (p.orientation==processes::PairOrientation::Forward||p.orientation==processes::PairOrientation::Reflected);
}
inline std::optional<PairPlan> parsePairPlan(std::string_view left,std::string_view right,
    std::string_view span,int width,bool reflected){
    if(width<2||width>512)return std::nullopt;
    const auto a=authoringNumber(left,0,unsigned(width-1)),b=authoringNumber(right,0,unsigned(width-1)),
        n=authoringNumber(span,1,unsigned(width));
    if(!a||!b||!n)return std::nullopt;
    PairPlan plan{{int(*a),int(*a+*n)},{int(*b),int(*b+*n)},
        reflected?processes::PairOrientation::Reflected:processes::PairOrientation::Forward};
    return validPairPlan(plan,width)?std::optional<PairPlan>(plan):std::nullopt;
}
inline std::optional<PairPlan> defaultPairPlan(const Session& s){
    const int width=s.lab().reference().width;
    if(width<2)return std::nullopt;
    if(s.regions().size()==2){
        const PairPlan p{s.regions()[0],s.regions()[1]};
        if(validPairPlan(p,width))return p;
    }
    // Explicit editable dialog defaults only; no automatic matching or
    // measurement-window edits. Odd picture width leaves a one-column gap.
    const int span=width/2;
    return PairPlan{{0,span},{width-span,width}};
}
struct PairCoordinate {std::size_t index=0;int leftX=0,rightX=0,row=0;};
class PairedPictureInspection {
public:
    bool enabled()const{return plan_.has_value();}
    const std::optional<PairPlan>& plan()const{return plan_;}
    std::uint64_t builds()const{return builds_;}
    void clear(){plan_.reset();key_.reset();value_.reset();reference_={};}
    bool configure(const Session& s,const PairPlan& p){
        if(!validPairPlan(p,s.lab().reference().width))return false;
        auto next=processes::observePairedPicture(s,p.left,p.right,p.orientation);
        if(!next)return false;
        plan_=p;reference_=s.lab().reference();key_=s.lab().revision();value_=std::move(next);++builds_;
        return true;
    }
    const processes::PairedPictureView* view(const Session& s){
        if(!plan_)return nullptr;
        const auto key=s.lab().revision();
        if(key_!=key){
            if(reference_!=s.lab().reference()){clear();return nullptr;}
            auto next=processes::observePairedPicture(s,plan_->left,plan_->right,plan_->orientation);
            if(!next){clear();return nullptr;}
            value_=std::move(next);key_=key;++builds_;
        }
        if(value_)value_->pendingSurface=s.pendingSurface()!=nullptr;
        return value_?&*value_:nullptr;
    }
    static std::optional<PairCoordinate> coordinateAt(const processes::PairedPictureView& v,int x,int y){
        if(v.width<=0||y<0||y>=v.height)return std::nullopt;
        int local=-1;
        if(x>=v.left.begin&&x<v.left.end)local=x-v.left.begin;
        else if(x>=v.right.begin&&x<v.right.end)local=v.orientation==processes::PairOrientation::Reflected?v.right.end-1-x:x-v.right.begin;
        if(local<0||local>=v.width)return std::nullopt;
        const auto i=std::size_t(y)*v.width+local;
        if(i>=v.pairs.size())return std::nullopt;
        return PairCoordinate{i,v.left.begin+local,v.rightColumn(local),y};
    }
    static const char* orientationName(const processes::PairedPictureView& v){return v.orientation==processes::PairOrientation::Reflected?"Reflected":"Forward";}
    static std::string summary(const processes::PairedPictureView& v){
        return std::string("Pair ")+orientationName(v)+" | green both equal "+std::to_string(v.equality[0])+
            " | amber original only "+std::to_string(v.equality[1])+" | cyan live only "+std::to_string(v.equality[2])+
            " | violet neither "+std::to_string(v.equality[3])+(v.pendingSurface?" | pending excluded":"");
    }
    static std::string detail(const processes::PairedPictureView& v,const PairCoordinate& c){
        if(c.index>=v.pairs.size())return {};
        const auto& p=v.pairs[c.index];
        const bool original=p.equality==processes::PairEquality::EqualBoth||p.equality==processes::PairEquality::ReferenceEqualOnly;
        const bool current=p.equality==processes::PairEquality::EqualBoth||p.equality==processes::PairEquality::CurrentEqualOnly;
        return "Pair L("+std::to_string(c.leftX)+","+std::to_string(c.row)+") / R("+std::to_string(c.rightX)+","+
            std::to_string(c.row)+") | original "+(original?"equal":"different")+" / live "+(current?"equal":"different")+
            " | changed L/R "+(p.leftChanged?"yes":"no")+"/"+(p.rightChanged?"yes":"no")+
            (v.pendingSurface?" | pending excluded":"");
    }
private:
    std::optional<PairPlan> plan_;
    Section reference_;
    Lab::Revision key_;
    std::optional<processes::PairedPictureView> value_;
    std::uint64_t builds_=0;
};
} // namespace sift::plasma::app

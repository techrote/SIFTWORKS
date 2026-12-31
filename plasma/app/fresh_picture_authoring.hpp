// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/virtual_authoring.hpp"
#include <string>
#include <sstream>

namespace sift::plasma::app {
// Palette IDs identify existing visual colours only. No physical process
// settings, laws, thicknesses, or equipment descriptions are authored here.
inline std::optional<examples::PictureStroke> pictureStroke(
        std::string_view shape,std::string_view x,std::string_view y,
        std::string_view width,std::string_view height,std::string_view colour,
        std::string_view match,std::string_view mirror,const Section& source){
    const auto xx=authoringNumber(x,0,source.width),yy=authoringNumber(y,0,source.height);
    const auto ww=authoringNumber(width,1,source.width),hh=authoringNumber(height,1,source.height);
    const auto cc=authoringNumber(colour,0,material_count-1);
    if(!xx||!yy||!ww||!hh||!cc)return {};
    examples::PictureStroke r{int(*xx),int(*yy),int(*ww),int(*hh)};
    if(shape=="rect")r.shape=examples::StencilShape::Rectangle;
    else if(shape=="ellipse")r.shape=examples::StencilShape::Ellipse;
    else if(shape=="diamond")r.shape=examples::StencilShape::Diamond;
    else return {};
    r.paint=static_cast<Material>(*cc);
    if(match!="any"){const auto m=authoringNumber(match,0,material_count-1);if(!m)return {};r.match=static_cast<Material>(*m);}
    if(mirror=="mirror")r.mirror=true;else if(mirror!="single")return {};
    if(!examples::validPictureStroke(source,r))return {};
    return r;
}
inline std::string pictureSnapshot(const Session& session){std::ostringstream out;session.save(out);return out.str();}
class FreshPictureDraft {
    Section source_;
    std::string snapshot_;
    std::vector<examples::PictureStroke> strokes_;
    std::vector<examples::PictureStroke> redo_;
public:
    static std::optional<FreshPictureDraft> begin(const Session& session){
        if(session.sequence()||session.pendingSurface()||session.lab().tick()||session.afterEtch()||
            !session.lab().reference().damage.empty())return {};
        FreshPictureDraft d;d.source_=session.lab().reference();d.snapshot_=pictureSnapshot(session);return d;
    }
    const Section& source()const{return source_;}
    const auto& strokes()const{return strokes_;}
    bool add(examples::PictureStroke r){
        if(strokes_.size()>=examples::maxPictureStrokes||!examples::validPictureStroke(source_,r))return false;
        strokes_.push_back(r);redo_.clear();return true;
    }
    bool canUndo()const{return !strokes_.empty();}
    bool canRedo()const{return !redo_.empty();}
    std::size_t redoCount()const{return redo_.size();}
    bool undo(){
        if(!canUndo())return false;
        redo_.push_back(strokes_.back());strokes_.pop_back();return true;
    }
    bool redo(){
        if(!canRedo()||strokes_.size()>=examples::maxPictureStrokes)return false;
        strokes_.push_back(redo_.back());redo_.pop_back();return true;
    }
    auto preview()const{return examples::previewFreshPicture(source_,strokes_);}
    bool accept(Session& current,bool explicitlyFresh)const{
        if(!explicitlyFresh||snapshot_!=pictureSnapshot(current))return false;
        return current.authorFreshPicture(source_,strokes_);
    }
};
} // namespace sift::plasma::app

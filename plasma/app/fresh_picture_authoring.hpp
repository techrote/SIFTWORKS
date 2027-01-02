// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/virtual_authoring.hpp"
#include "examples/fresh_picture_canvas.hpp"
#include "examples/fresh_palette_remap.hpp"
#include "examples/fresh_picture_exchange.hpp"
#include "examples/fresh_picture_wrap.hpp"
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
inline std::optional<examples::BucketFill> pictureBucket(
        std::string_view x,std::string_view y,std::string_view w,std::string_view h,
        std::string_view sx,std::string_view sy,std::string_view colour,bool overrideBoundary,
        const Section& source){
    auto xx=authoringNumber(x,0,source.width),yy=authoringNumber(y,0,source.height);
    auto ww=authoringNumber(w,1,source.width),hh=authoringNumber(h,1,source.height);
    auto aa=authoringNumber(sx,0,source.width),bb=authoringNumber(sy,0,source.height);
    auto cc=authoringNumber(colour,0,material_count-1);
    if(!xx||!yy||!ww||!hh||!aa||!bb||!cc)return {};
    return examples::BucketFill{{int(*xx),int(*yy),int(*ww),int(*hh)},int(*aa),int(*bb),static_cast<Material>(*cc),!overrideBoundary};
}
inline std::optional<examples::CanvasFrame> pictureCanvasFrame(
        std::string_view x,std::string_view y,std::string_view w,std::string_view h){
    auto parse=[](std::string_view text)->std::optional<int>{
        int v=0;const auto result=std::from_chars(text.data(),text.data()+text.size(),v);
        if(text.empty()||result.ec!=std::errc{}||result.ptr!=text.data()+text.size()||v< -511||v>512)return {};
        return v;
    };
    auto xx=parse(x),yy=parse(y);auto ww=authoringNumber(w,1,512),hh=authoringNumber(h,1,512);
    if(!xx||!yy||!ww||!hh)return {};
    return examples::CanvasFrame{*xx,*yy,int(*ww),int(*hh)};
}
// Shared strict request parser for the fictional wrap review entry points.
inline std::optional<examples::PictureWrap> pictureWrapRequest(
        const std::array<std::string,6>& fields,const Section& source){
    auto x=authoringNumber(fields[0],0,source.width),y=authoringNumber(fields[1],0,source.height);
    auto w=authoringNumber(fields[2],1,source.width),h=authoringNumber(fields[3],1,source.height);
    auto signedOffset=[](const std::string& t)->std::optional<int>{
        int value=0;auto result=std::from_chars(t.data(),t.data()+t.size(),value);
        if(t.empty()||result.ec!=std::errc{}||result.ptr!=t.data()+t.size())return {};
        return value;
    };
    auto dx=signedOffset(fields[4]),dy=signedOffset(fields[5]);
    if(!x||!y||!w||!h||!dx||!dy)return {};
    examples::PictureWrap op{{int(*x),int(*y),int(*w),int(*h)},*dx,*dy};
    if(!examples::validMotifRect(source,op.rect))return {};
    return op;
}
inline std::string pictureSnapshot(const Session& session){std::ostringstream out;session.save(out);return out.str();}
class FreshPictureDraft {
    Section source_;
    std::string snapshot_;
    std::vector<PictureOperation> operations_;
    std::vector<PictureOperation> redo_;
public:
    static std::optional<FreshPictureDraft> begin(const Session& session){
        if(session.sequence()||session.pendingSurface()||session.lab().tick()||session.afterEtch()||
            !session.lab().reference().damage.empty())return {};
        FreshPictureDraft d;d.source_=session.lab().reference();d.snapshot_=pictureSnapshot(session);return d;
    }
    const Section& source()const{return source_;}
    // Legacy stencil-only inspection; mixed history is exposed by operations().
    auto strokes()const{std::vector<examples::PictureStroke> out;
        for(const auto& op:operations_)if(auto* r=std::get_if<examples::PictureStroke>(&op))out.push_back(*r);
        return out;
    }
    const auto& operations()const{return operations_;}
    bool hasBucket()const{return std::any_of(operations_.begin(),operations_.end(),
        [](const auto& op){return std::holds_alternative<examples::BucketFill>(op);});}
    bool hasNonStencil()const{return std::any_of(operations_.begin(),operations_.end(),
        [](const auto& op){return !std::holds_alternative<examples::PictureStroke>(op);});}
    examples::BucketPreview bucketPreview(const examples::BucketFill& op)const{
        auto p=preview();if(!p)return {};
        return examples::previewFreshBucket(p->picture,op);
    }
    bool addBucket(const examples::BucketFill& op){
        if(operations_.size()>=examples::maxPictureStrokes||
            bucketPreview(op).status!=examples::BucketStatus::Changed)return false;
        operations_.push_back(op);redo_.clear();return true;
    }
    bool add(examples::PictureStroke r){
        auto p=preview();if(!p||operations_.size()>=examples::maxPictureStrokes||!examples::validPictureStroke(p->picture,r))return false;
        operations_.push_back(r);redo_.clear();return true;
    }
    std::optional<std::string> copyClipboard(std::optional<examples::PictureRect> crop={})const{
        auto p=preview();if(!p)return {};
        return crop?examples::encodePictureClipboard(p->picture,*crop):examples::encodePictureClipboard(p->picture);
    }
    bool addClipboard(ClipboardEdit edit){
        if(operations_.size()>=examples::maxPictureStrokes||edit.text.size()>examples::pictureClipboardMaxBytes)return false;
        const auto p=preview();if(!p)return false;
        PictureOperation op=std::move(edit);
        if(!previewPictureOperations(p->picture,std::span(&op,1)))return false;
        operations_.push_back(std::move(op));redo_.clear();return true;
    }
    // A reviewed frame belongs to one exact current draft picture and frame.
    // The ordinary palette replacement operation retains undo/redo semantics.
    bool stageCanvas(const Section& reviewedSource,const examples::CanvasPreview& reviewed,
                     examples::CanvasFrame submitted,bool allowCrop){
        const auto current=preview();
        if(!current||submitted!=reviewed.frame)return false;
        const auto accepted=examples::acceptFreshCanvas(reviewedSource,current->picture,submitted,
            allowCrop?examples::CanvasCropPolicy::AllowReviewedOccupiedCrop:
                      examples::CanvasCropPolicy::PreserveOccupied);
        if(!accepted||accepted->picture!=reviewed.picture||accepted->retained!=reviewed.retained||
           accepted->discarded!=reviewed.discarded||accepted->emptyPadding!=reviewed.emptyPadding||
           accepted->occupiedDiscarded!=reviewed.occupiedDiscarded)return false;
        if(accepted->picture.width==current->picture.width&&accepted->picture.height==current->picture.height&&
           accepted->picture.cells==current->picture.cells)return false;
        auto text=examples::encodePictureClipboard(accepted->picture);
        return text&&addClipboard({std::move(*text),0,0,examples::MotifPaste::ReplaceAll,true});
    }
    // Reviewed simultaneous recolouring becomes one ordinary bounded palette
    // stamp. This retains the existing edit history and fresh-reference guard.
    bool stagePaletteRemap(const Section& reviewedSource,
                           const examples::PaletteRemapPreview& reviewed,
                           const examples::PaletteRemap& submitted){
        const auto current=preview();
        if(!current)return false;
        auto accepted=examples::acceptFreshPaletteRemap(reviewedSource,current->picture,reviewed,submitted);
        if(!accepted||!accepted->changed)return false;
        auto text=examples::encodePictureClipboard(accepted->picture,submitted.rect);
        return text&&addClipboard({std::move(*text),submitted.rect.x,submitted.rect.y,
            examples::MotifPaste::ReplaceAll,false});
    }
    // Reviewed disjoint image exchange, recorded once as a bounded palette
    // stamp. The existing canvas dimensions/title and fresh-reference guard stay.
    bool stagePictureExchange(const Section& reviewedSource,
                              const examples::PictureExchangePreview& reviewed,
                              const examples::PictureExchange& submitted){
        auto current=preview();
        if(!current)return false;
        auto accepted=examples::acceptFreshPictureExchange(reviewedSource,current->picture,reviewed,submitted);
        if(!accepted||!accepted->changed)return false;
        auto text=examples::encodePictureClipboard(accepted->picture);
        return text&&addClipboard({std::move(*text),0,0,examples::MotifPaste::ReplaceAll,false});
    }
    // Reviewed cyclic shift is one same-size bounded picture stamp.
    bool stagePictureWrap(const Section& reviewedSource,
                          const examples::PictureWrapPreview& reviewed,
                          const examples::PictureWrap& submitted){
        const auto current=preview();
        if(!current)return false;
        auto accepted=examples::acceptFreshPictureWrap(reviewedSource,current->picture,reviewed,submitted);
        if(!accepted||!accepted->changed)return false;
        auto text=examples::encodePictureClipboard(accepted->picture,submitted.rect);
        return text&&addClipboard({std::move(*text),submitted.rect.x,submitted.rect.y,
            examples::MotifPaste::ReplaceAll,false});
    }
    bool canUndo()const{return !operations_.empty();}
    bool canRedo()const{return !redo_.empty();}
    std::size_t redoCount()const{return redo_.size();}
    bool undo(){
        if(!canUndo())return false;
        redo_.push_back(operations_.back());operations_.pop_back();return true;
    }
    bool redo(){
        if(!canRedo()||operations_.size()>=examples::maxPictureStrokes)return false;
        operations_.push_back(redo_.back());redo_.pop_back();return true;
    }
    std::optional<examples::FreshPicturePreview> preview()const{return previewPictureOperations(source_,operations_);}
    bool sourceStillCurrent(const Session& current)const{return snapshot_==pictureSnapshot(current);}
    bool accept(Session& current,bool explicitlyFresh)const{
        if(!explicitlyFresh||snapshot_!=pictureSnapshot(current))return false;
        return current.authorFreshPicture(source_,operations_);
    }
};
} // namespace sift::plasma::app

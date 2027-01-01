// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "examples/fresh_picture_stencil.hpp"
#include "examples/fresh_picture_bucket.hpp"
#include "examples/picture_clipboard.hpp"
#include <variant>
namespace sift::plasma::app {
// Ordered drawing operations; no simulated process or live-state writes.
struct ClipboardEdit {
    std::string text;
    int x=0,y=0;
    examples::MotifPaste rule=examples::MotifPaste::ReplaceAll;
    bool freshReference=false;
};
using PictureOperation=std::variant<examples::PictureStroke,examples::BucketFill,ClipboardEdit>;
// Count the union of changed coordinates, including added or removed picture bounds.
inline std::size_t pictureDifference(const Section& a,const Section& b){
    std::size_t n=0;
    for(int y=0;y<std::max(a.height,b.height);++y)
        for(int x=0;x<std::max(a.width,b.width);++x){
            const bool aa=a.inside(x,y),bb=b.inside(x,y);
            if(aa!=bb||(aa&&a.at(x,y)!=b.at(x,y)))++n;
        }
    return n;
}
inline std::optional<examples::FreshPicturePreview> previewPictureOperations(
        const Section& source,std::span<const PictureOperation> ops){
    if(!source.valid()||!source.damage.empty()||ops.size()>examples::maxPictureStrokes)return {};
    examples::FreshPicturePreview out;out.picture=source;out.before=source.count();
    for(const auto& op:ops){
        if(const auto* r=std::get_if<examples::PictureStroke>(&op)){
            auto one=examples::previewFreshPicture(out.picture,std::span(r,1));
            if(!one)return {};
            out.strokes.push_back(one->strokes.front());out.picture=std::move(one->picture);
        }else if(const auto* b=std::get_if<examples::BucketFill>(&op)){
            auto one=examples::previewFreshBucket(out.picture,*b);
            if(one.status!=examples::BucketStatus::Changed)return {};
            auto n=one.selected.size();out.strokes.push_back({n,n,n});out.picture=std::move(one.picture);
        }else{
            const auto& c=std::get<ClipboardEdit>(op);
            if(c.freshReference){
                auto one=examples::decodePictureClipboard(c.text);
                if(!one)return {};
                const auto n=pictureDifference(out.picture,*one);
                if(!n)return {};
                out.strokes.push_back({n,n,n});out.picture=std::move(*one);
            }else{
                auto one=examples::previewPictureClipboardPaste(out.picture,c.text,c.x,c.y,c.rule);
                if(!one||!one->changed)return {};
                out.strokes.push_back({one->considered,one->considered-one->skipped,one->changed});
                out.picture=std::move(one->picture);
            }
        }
    }
    out.changedCoordinates=pictureDifference(source,out.picture);
    out.after=out.picture.count();return out;
}
}

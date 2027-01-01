// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "examples/fresh_picture_stencil.hpp"
#include "examples/fresh_picture_bucket.hpp"
#include <variant>
namespace sift::plasma::app {
// Ordered drawing operations; no simulated process or live-state writes.
using PictureOperation=std::variant<examples::PictureStroke,examples::BucketFill>;
inline std::optional<examples::FreshPicturePreview> previewPictureOperations(
        const Section& source,std::span<const PictureOperation> ops){
    if(!source.valid()||!source.damage.empty()||ops.size()>examples::maxPictureStrokes)return {};
    examples::FreshPicturePreview out;out.picture=source;out.before=source.count();
    for(const auto& op:ops){
        if(const auto* r=std::get_if<examples::PictureStroke>(&op)){
            auto one=examples::previewFreshPicture(out.picture,std::span(r,1));
            if(!one)return {};
            out.strokes.push_back(one->strokes.front());out.picture=std::move(one->picture);
        }else{
            auto one=examples::previewFreshBucket(out.picture,std::get<examples::BucketFill>(op));
            if(one.status!=examples::BucketStatus::Changed)return {};
            auto n=one.selected.size();out.strokes.push_back({n,n,n});out.picture=std::move(one.picture);
        }
    }
    for(std::size_t i=0;i<source.cells.size();++i)out.changedCoordinates+=out.picture.cells[i]!=source.cells[i];
    out.after=out.picture.count();return out;
}
}

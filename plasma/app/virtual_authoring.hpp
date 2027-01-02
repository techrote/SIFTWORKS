// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/session.hpp"
#include <charconv>
#include <string_view>

namespace sift::plasma::app {
// Native editor fields describe only arbitrary virtual cell bounds. Parsing
// must reject partial, signed, out-of-range and overflowing input, rather
// than quietly rewriting an author's requested goal.
inline std::optional<unsigned> authoringNumber(std::string_view text,unsigned low,unsigned high){
    unsigned value=0;
    if(text.empty())return std::nullopt;
    auto result=std::from_chars(text.data(),text.data()+text.size(),value);
    if(result.ec!=std::errc{}||result.ptr!=text.data()+text.size()||value<low||value>high)
        return std::nullopt;
    return value;
}
inline std::optional<SequenceStage> sequenceRow(Mode mode,bool coating,std::string_view source,
                                               std::string_view goal,std::string_view turns){
    const auto s=authoringNumber(source,0,100),g=authoringNumber(goal,1,10000),t=authoringNumber(turns,1,1000);
    if(!s||!g||!t||(coating?!sequenceCoating(mode):!sequencePreparation(mode)))return std::nullopt;
    return SequenceStage{mode,*s,*g,*t};
}
inline std::optional<examples::GalleryBay> galleryRow(std::string_view width,std::string_view shallow,
                                                      std::string_view extra,bool open){
    auto w=authoringNumber(width,3,9),s=authoringNumber(shallow,2,5),e=authoringNumber(extra,2,5);
    if(!w||!s||!e)return std::nullopt;
    return examples::GalleryBay{*w,*s,*e,open};
}
} // namespace sift::plasma::app

// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "fresh_picture_motif.hpp"
#include <charconv>
#include <string_view>

namespace sift::plasma::examples {
// Human-editable, bounded interchange of fictional palette pictures only.
// Never carries history, severity, seed, physical units or process operation.
// An imported drawing is a fresh independent reference or a clipboard stamp;
// a consumer must separately confirm replacement and protect live activity.
inline constexpr std::string_view pictureClipboardHeader="SIFTWORKS-PICTURE 1";
inline constexpr std::string_view pictureClipboardLabel="Imported virtual picture";
inline constexpr std::size_t pictureClipboardMaxBytes=512u*514u+64u;
inline constexpr std::string_view pictureClipboardAlphabet=".IMFCGAS";
static_assert(material_count==8);
inline char pictureGlyph(Material m) {
    switch(m){
        case Material::Empty: return '.';
        case Material::InP: return 'I';
        case Material::Mask: return 'M';
        case Material::Film: return 'F';
        case Material::SiC: return 'C';
        case Material::GaN: return 'G';
        case Material::AlGaN: return 'A';
        case Material::Si: return 'S';
        default: return '\0';
    }
}
inline std::optional<Material> glyphPictureMaterial(char c){
    switch(c){
        case '.': return Material::Empty;
        case 'I': return Material::InP;
        case 'M': return Material::Mask;
        case 'F': return Material::Film;
        case 'C': return Material::SiC;
        case 'G': return Material::GaN;
        case 'A': return Material::AlGaN;
        case 'S': return Material::Si;
        default: return std::nullopt;
    }
}
// Exact crop, no clipping or metadata loss. Even all-zero aligned severity
// is refused, because the interchange intentionally has no severity field.
inline std::optional<std::string> encodePictureClipboard(const Section& source,PictureRect r){
    if(!source.valid()||!source.damage.empty()||!validMotifRect(source,r))return std::nullopt;
    std::string s(pictureClipboardHeader);
    s+='\n';s+=std::to_string(r.width);s+=' ';s+=std::to_string(r.height);s+='\n';
    s.reserve(s.size()+std::size_t(r.width+1)*r.height);
    for(int y=r.y;y<r.y+r.height;++y){
        for(int x=r.x;x<r.x+r.width;++x)s+=pictureGlyph(source.at(x,y));
        s+='\n';
    }
    return s;
}
inline std::optional<std::string> encodePictureClipboard(const Section& source){
    return encodePictureClipboard(source,{0,0,source.width,source.height});
}
// Strict LF or CRLF line grammar; optional absence of final line separator.
// No expansion, clipping, interpolation, non-palette symbols or auto guessing.
inline std::optional<Section> decodePictureClipboard(std::string_view text){
    if(text.size()>pictureClipboardMaxBytes)return std::nullopt;
    auto line=[&]()->std::optional<std::string_view>{
        if(text.empty())return std::nullopt;
        auto n=text.find('\n');
        auto s=text.substr(0,n);
        if(n==std::string_view::npos)text={};
        else {text.remove_prefix(n+1);if(!s.empty()&&s.back()=='\r')s.remove_suffix(1);}
        return s;
    };
    auto h=line();if(!h||*h!=pictureClipboardHeader)return std::nullopt;
    auto d=line();if(!d)return std::nullopt;
    auto split=d->find(' ');if(split==std::string_view::npos)return std::nullopt;
    auto parse=[](std::string_view token)->std::optional<int>{
        if(token.empty()||token.size()>3||token.front()<'1'||token.front()>'9')return std::nullopt;
        int v=0;auto [end,ec]=std::from_chars(token.data(),token.data()+token.size(),v);
        if(ec!=std::errc{}||end!=token.data()+token.size()||v<1||v>512)return std::nullopt;
        return v;
    };
    auto w=parse(d->substr(0,split)),height=parse(d->substr(split+1));
    if(!w||!height)return std::nullopt;
    Section out{*w,*height,std::string(pictureClipboardLabel),{}};
    out.cells.reserve(std::size_t(*w)*(*height));
    for(int y=0;y<*height;++y){
        auto row=line();if(!row||row->size()!=static_cast<std::size_t>(*w))return std::nullopt;
        for(char c:*row){auto m=glyphPictureMaterial(c);if(!m)return std::nullopt;out.cells.push_back(*m);}
    }
    if(!text.empty()||!out.valid())return std::nullopt;
    return out;
}
// Stamp exactly parsed dimensions using the existing three visual paste rules.
// The immutable destination is always unchanged; no Session entry point here.
inline std::optional<MotifPreview> previewPictureClipboardPaste(const Section& dest,
        std::string_view text,int x,int y,MotifPaste rule){
    if(!dest.valid()||!dest.damage.empty()||unsigned(rule)>unsigned(MotifPaste::EmptyDestinationOnly))return std::nullopt;
    const auto source=decodePictureClipboard(text);
    if(!source||!validMotifRect(dest,{x,y,source->width,source->height}))return std::nullopt;
    MotifPreview out{dest,source->width,source->height};
    for(int v=0;v<source->height;++v)for(int u=0;u<source->width;++u){
        const auto colour=source->at(u,v);
        auto& cell=out.picture.cells[std::size_t(y+v)*dest.width+x+u];
        ++out.considered;
        if((rule==MotifPaste::SkipEmptySource&&colour==Material::Empty)||
           (rule==MotifPaste::EmptyDestinationOnly&&cell!=Material::Empty)){++out.skipped;continue;}
        if(cell==colour){++out.unchanged;continue;}
        cell=colour;++out.changed;
    }
    return out;
}
inline std::optional<MotifPreview> acceptPictureClipboardPaste(const Section& expected,
        const Section& actual,std::string_view reviewedText,std::string_view currentText,
        int x,int y,MotifPaste rule){
    if(expected!=actual||reviewedText!=currentText)return std::nullopt;
    return previewPictureClipboardPaste(actual,currentText,x,y,rule);
}
} // namespace sift::plasma::examples

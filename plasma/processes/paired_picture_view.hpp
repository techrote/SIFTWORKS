// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../app/session.hpp"

namespace sift::plasma::processes {
// A picture-registration diagnostic for authored repeated motifs. These are
// toy color coordinates, not metrology, uniformity, process efficacy, physical
// material identity, or fabrication/machine advice.
enum class PairOrientation : std::uint8_t { Forward, Reflected };
enum class PairEquality : std::uint8_t { EqualBoth, ReferenceEqualOnly, CurrentEqualOnly, DifferentBoth };
struct PairedPixel {
    PairEquality equality;
    bool leftChanged=false,rightChanged=false;
    bool operator==(const PairedPixel&)const=default;
};
struct PairedPictureView {
    FeatureWindow left,right;
    PairOrientation orientation=PairOrientation::Forward;
    int width=0,height=0; // width of ONE selected picture interval
    // Local row-major coordinates for the pair; no persisted identity.
    std::vector<PairedPixel> pairs;
    std::array<std::uint64_t,4> equality{};
    std::array<std::uint64_t,4> changed{}; // bits 1=left, 2=right; flags compare with original colors
    std::size_t committedEntries=0;
    bool pendingSurface=false;
    int rightColumn(int localX)const {
        return orientation==PairOrientation::Reflected?right.end-1-localX:right.begin+localX;
    }
};
// Exactly two ordered, equal-width nonoverlapping windows. The gap is ignored.
// No resampling, best-fit alignment, inference, or implicit region replacement.
inline std::optional<PairedPictureView> pairedPicture(const Section& ref,const Section& current,
    FeatureWindow left,FeatureWindow right,PairOrientation orientation=PairOrientation::Forward){
    if(!ref.valid()||!current.valid()||ref.width!=current.width||ref.height!=current.height||
       ref.specimen!=current.specimen||left.begin<0||left.end<=left.begin||right.begin<left.end||
       right.end<=right.begin||right.end>ref.width||left.end-left.begin!=right.end-right.begin||
       (orientation!=PairOrientation::Forward&&orientation!=PairOrientation::Reflected))return std::nullopt;
    PairedPictureView out{};out.left=left;out.right=right;out.orientation=orientation;
    out.width=left.end-left.begin;out.height=ref.height;
    out.pairs.reserve(std::size_t(out.width)*out.height);
    for(int y=0;y<out.height;++y)for(int x=0;x<out.width;++x){
        const auto a=ref.at(left.begin+x,y),b=ref.at(out.rightColumn(x),y);
        const auto c=current.at(left.begin+x,y),d=current.at(out.rightColumn(x),y);
        const bool original=a==b,now=c==d;
        const auto cls=original?(now?PairEquality::EqualBoth:PairEquality::ReferenceEqualOnly):
                              (now?PairEquality::CurrentEqualOnly:PairEquality::DifferentBoth);
        PairedPixel p{cls,a!=c,b!=d};
        ++out.equality[static_cast<unsigned>(cls)];
        ++out.changed[unsigned(p.leftChanged)+2u*unsigned(p.rightChanged)];
        out.pairs.push_back(p);
    }
    return out;
}
inline std::optional<PairedPictureView> observePairedPicture(const app::Session& s,
    FeatureWindow left,FeatureWindow right,PairOrientation orientation=PairOrientation::Forward){
    auto r=pairedPicture(s.lab().reference(),s.lab().section(),left,right,orientation);
    if(r){r->committedEntries=s.lab().history().size();r->pendingSurface=s.pendingSurface()!=nullptr;}
    return r;
}
} // namespace sift::plasma::processes

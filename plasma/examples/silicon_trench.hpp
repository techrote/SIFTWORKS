// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <array>
namespace sift::plasma::examples {
struct TrenchOpening { int left,right; constexpr int width()const{return right-left;} };
struct TrenchFixture {
    Section section;
    int surface=0,split=0;
    std::array<TrenchOpening,2> openings{};
};
TrenchFixture siliconTrenches(bool sealed=false);
struct TrenchMetrics {
    unsigned siRemoved=0, maskLost=0, retainedFilm=0, sidewallFilm=0, floorFilm=0;
    struct Feature {
        unsigned depth=0, removed=0, underMaskRemoved=0, edgeTurns=0, maximumWidth=0;
        // Actual contiguous removed Si span in each row relative to the original Si surface.
        std::vector<unsigned> widthByDepth;
        bool operator==(const Feature&)const=default;
    };
    std::array<Feature,2> feature{};
    bool operator==(const TrenchMetrics&)const=default;
};
TrenchMetrics measureTrenches(const TrenchFixture&,const Section&);
}

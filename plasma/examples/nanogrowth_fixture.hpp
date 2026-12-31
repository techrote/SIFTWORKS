// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../processes/nanogrowth.hpp"
namespace sift::plasma::examples {
struct NanoFixture {
    Section section;
    std::vector<processes::NanoSeed> seeds;
};
NanoFixture patternedNanoFixture();
}

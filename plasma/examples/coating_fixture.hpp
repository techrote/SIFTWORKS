// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
namespace sift::plasma::examples {
// Abstract compound-semiconductor topography. Cell dimensions are illustrative.
Section coatingTopography();
struct FilmRegions { unsigned total=0, upper=0, wall=0, floor=0, enclosed=0; };
FilmRegions measureCoating(const Section& start,const Section& current);
}

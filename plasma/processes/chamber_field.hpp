// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <cstdint>
#include <vector>
namespace sift::plasma::processes {
// Fictional unitless disk and shape families for a teaching/game view only.
// They describe neither actual reactors nor measured material flux.
enum class FieldFamily { BroadDome, FlatPlate, DiffuseCloud, DirectedSpot };
struct FieldSpec {
    FieldFamily family=FieldFamily::BroadDome;
    unsigned radius=12; // integer drawing-grid radius, 4..32
    int sourceX=0, sourceY=0; // drawing-grid offset, inside disk
    int sinkX=0, sinkY=0;
    unsigned sourceWeight=60, sinkWeight=0, spread=40; // toy sliders 0..100
};
struct FieldSite {
    int x=0,y=0;
    unsigned radiusSquared=0, band=0; // centre, middle, edge
    std::uint64_t source=0, sink=0, retained=0;
    // Qualitative arrival-direction histogram, left/normal/right, sums to retained.
    std::array<std::uint64_t,3> directions{};
};
struct FieldBand {
    unsigned sites=0;
    std::uint64_t source=0,sink=0,retained=0;
};
struct Field {
    FieldSpec spec;
    std::vector<FieldSite> sites; // row-major integer centres inside circular disk
    std::array<FieldBand,3> bands{};
    std::uint64_t source=0,sink=0,retained=0;
    std::array<std::uint64_t,3> directions{};
};
Field sampleField(FieldSpec spec);
struct FeatureSample {
    // Ratio of this site's retained weight to mean over disk (1.0 = mean).
    double relativeFlux=0;
    // Fractions conditional on local nonzero retained weight; zero when dark.
    std::array<double,3> arrivalFractions{};
    // Fraction of local source removed by the toy sink (zero if no source).
    double sinkFraction=0;
    // Site shares of disk source, sink and retained totals; each sum is 1 when nonzero.
    double sourceShare=0,sinkShare=0,retainedShare=0;
};
// Read-only bridge for a later feature-model consumer. No change to Lab.
FeatureSample featureSample(const Field& field,int x,int y);
// Return per-band mean relative to whole-disk mean, or zero for dark/empty.
double bandRelativeFlux(const Field& field,unsigned band);
}

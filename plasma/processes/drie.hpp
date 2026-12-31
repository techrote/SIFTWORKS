// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <iosfwd>
namespace sift::plasma::processes {
// Abstract numerical intent only: no gas/pressure/RF/time or machine controls.
enum class DeepEtchStyle : unsigned { Cyclic, Unprotected, SmoothReference };
enum class DeepEtchPhase : unsigned { Coat, Clear, Remove, Continuous };
struct DeepEtchKnobs {
    unsigned activity=100; // normalized virtual packet supply, not a physical setting
    unsigned coatTicks=2, clearTicks=4, removeTicks=6; // model tick counts only
    bool valid() const;
    bool operator==(const DeepEtchKnobs&)const=default;
};
struct DeepEtchCursor {
    unsigned completedCycles=0, phaseTick=0;
    DeepEtchPhase phase=DeepEtchPhase::Coat;
    bool operator==(const DeepEtchCursor&)const=default;
};
struct DeepEtchPlan { Controls controls; SourceProfile profile; };
bool validDeepEtchCursor(DeepEtchStyle,const DeepEtchKnobs&,const DeepEtchCursor&);
DeepEtchCursor initialDeepEtchCursor(DeepEtchStyle);
DeepEtchPlan deepEtchPlan(DeepEtchStyle,DeepEtchPhase,const DeepEtchKnobs&);
Delta stepDeepEtch(Lab&,DeepEtchStyle,const DeepEtchKnobs&,DeepEtchCursor&);
// Separate phase checkpoint: the engine's Lab save retains all material and packet state.
// The future app can store this small versioned record in its session envelope.
void saveDeepEtchCursor(std::ostream&,DeepEtchStyle,const DeepEtchKnobs&,const DeepEtchCursor&);
void loadDeepEtchCursor(std::istream&,DeepEtchStyle&,DeepEtchKnobs&,DeepEtchCursor&);
}

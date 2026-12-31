// SPDX-License-Identifier: GPL-3.0-only
#include "model/lab.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace sift::plasma;
namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
void pass(bool condition, const char* message) {
    require(condition, message);
    std::cout << "PASS " << message << '\n';
}
constexpr auto E = Material::Empty;
constexpr auto I = Material::InP;
constexpr auto G = Material::GaN;
constexpr auto C = Material::SiC;
constexpr auto A = Material::AlGaN;
constexpr auto F = Material::Film;
constexpr auto M = Material::Mask;
constexpr auto id(Material m) { return static_cast<unsigned>(m); }
Section specimen() {
    // Single source column isolates access and acceptance from random choice.
    return {1, 6, "Single-column lip and shadow", {E, I, E, G, C, A}};
}
SourceProfile etch() {
    SourceProfile p;
    p.packetsPerStep = 2; p.directFraction = 100; p.directSpread = 0;
    p.neutralSpread = 0; p.tilt = 0; p.etchYield.fill(0);
    p.etchYield[id(I)] = 100; p.etchYield[id(G)] = 100;
    return p;
}
bool deltaIs(const Delta& d, unsigned emitted, unsigned etched, unsigned deposited,
             unsigned escaped = 0, unsigned blocked = 0, unsigned rejected = 0) {
    return d.emitted == emitted && d.etched == etched && d.deposited == deposited &&
           d.escaped == escaped && d.blocked == blocked && d.rejected == rejected;
}
std::string snapshot(const Lab& lab) {
    std::ostringstream out;
    lab.save(out);
    return out.str();
}
Lab reopen(const std::string& s) {
    std::istringstream in(s);
    return Lab::load(in);
}
std::vector<std::string> lines(const std::string& s) {
    std::istringstream in(s);
    std::vector<std::string> result;
    for (std::string line; std::getline(in, line);) result.push_back(line);
    return result;
}
std::string serializeLines(const std::vector<std::string>& ls) {
    std::ostringstream out;
    for (const auto& l : ls) out << l << '\n';
    return out.str();
}
bool rejects(const std::string& s) {
    try { (void)reopen(s); }
    catch (const std::exception&) { return true; }
    return false;
}
}
int main() {
    try {
        const auto start = specimen();
        const Controls active{Operation::Etch, 100, 12, 99};
        const auto p = etch();
        Lab open(start, 19, 2, 1), closed(start, 19, 2, 1);
        require(open.setControls(active) && closed.setControls(active), "fixture control setup");
        auto immutable = p; immutable.etchYield[id(I)] = 0;
        const auto d = open.step(p), blocked = closed.step(immutable);
        pass(deltaIs(d, 2, 2, 0) && open.section().cells == std::vector<Material>{E,E,E,E,C,A},
             "same-step packet 2 uses newly exposed GaN after packet 1 removes InP lip");
        pass(deltaIs(blocked, 2, 0, 0, 0, 2) && closed.section() == start,
             "identical opaque lip with zero InP yield blocks both packets and preserves shadow");
        Counts removed{}; removed[id(I)] = 1; removed[id(G)] = 1;
        Counts afterEtch{}; afterEtch[id(E)] = 4; afterEtch[id(C)] = 1; afterEtch[id(A)] = 1;
        pass(open.ledger().removed == removed && open.ledger().added == Counts{} &&
             open.section().count() == afterEtch && open.diagnostics().maxNetRecess == 3 &&
             open.reference() == start && open.balanced() && closed.balanced() &&
             open.etchRemaining() == 0 && open.filmRemaining() == 1,
             "literal per-material occupancy, original and separate stock at etch checkpoint");
        const auto checkpoint = snapshot(open);
        auto restored = reopen(checkpoint);
        pass(snapshot(restored) == checkpoint && restored.history().size() == 1 &&
             restored.history()[0].controls == active && restored.history()[0].profile == p &&
             deltaIs(restored.history()[0].delta, 2, 2, 0),
             "saved etched specimen reopens with exact original controls, profile and first step");

        // Real next action after reopening, not just a byte-for-byte round trip.
        auto film = p; film.packetsPerStep = 3; film.depositYield = 100; film.depositMaterial = F;
        const Controls deposit{Operation::Deposit, 100, 31, 74};
        require(open.setControls(deposit) && restored.setControls(deposit), "deposition control");
        const auto u = open.step(film), r = restored.step(film);
        pass(deltaIs(u, 1, 0, 1) && deltaIs(r, 1, 0, 1) &&
             open.section().cells == std::vector<Material>{E,E,E,F,C,A},
             "post-etch film lands immediately above surviving SiC; one unit stock bounds three requested");
        Counts added{}; added[id(F)] = 1;
        Counts afterFilm = afterEtch; --afterFilm[id(E)]; ++afterFilm[id(F)];
        const auto& l = restored.ledger();
        pass(snapshot(open) == snapshot(restored) && restored.section().count() == afterFilm &&
             l.removed == removed && l.added == added && l.emittedEtch == 2 && l.emittedFilm == 1 &&
             l.acceptedEtch == 2 && l.acceptedFilm == 1 && l.blocked == 0 && l.rejected == 0 &&
             l.escaped == 0 && restored.etchRemaining() == 0 && restored.filmRemaining() == 0 &&
             restored.diagnostics().maxNetRecess == 2 && restored.balanced() &&
             restored.history().size() == 2 && restored.history()[1].controls == deposit &&
             restored.history()[1].profile == film && deltaIs(restored.history()[1].delta, 1, 0, 1),
             "literal post-film geometry and stocks plus exact uninterrupted/restored history");
        pass(deltaIs(restored.step(film), 0, 0, 0) && restored.section()==open.section(),
             "empty film stock cannot create supported film in a later step");

        auto off = active; off.source = 0;
        Lab idle(start, 19, 2, 1), fresh(start, 19, 2, 1);
        require(idle.setControls(off) && fresh.setControls(active), "source control setup");
        pass(deltaIs(idle.step(p), 0, 0, 0) && idle.section() == start &&
             idle.etchRemaining() == 2 && idle.filmRemaining() == 1 &&
             idle.ledger() == Ledger{} && idle.history().size() == 1,
             "zero-source step changes history only; geometry and inventories remain untouched");
        require(idle.setControls(active), "re-enable source");
        idle.step(p); fresh.step(p);
        pass(idle.section() == fresh.section() && idle.ledger() == fresh.ledger(),
             "re-enabling source does not alter literal access result");

        // v1 fixture layout: 3 header lines, 2 sections each header + six rows,
        // then ledger, counts, single step history, END. These mutations are
        // independent handwritten corruptions, not new model serialization logic.
        const auto originalLines = lines(checkpoint);
        require(originalLines.size() == 21, "v1 snapshot fixture format changed");
        auto corrupt = originalLines;
        corrupt[15] = "7"; // surviving SiC replaced by Si; occupancy remains occupied.
        pass(rejects(serializeLines(corrupt)), "snapshot rejecting wrong material identity despite unchanged occupied count");
        corrupt = originalLines;
        corrupt[19] = "1" + corrupt[19].substr(1); // etch history relabelled Deposit
        pass(rejects(serializeLines(corrupt)), "snapshot rejects operation/history mismatch");
        auto masked = start; masked.cells[0] = M;
        const Lab protectedSample(masked, 19, 2, 1);
        auto maskLines = lines(snapshot(protectedSample));
        require(maskLines[11] == "2" && maskLines[13] == "0", "mask fixture layout changed");
        maskLines[11] = "0"; maskLines[13] = "2";
        pass(rejects(serializeLines(maskLines)), "mask location cannot be reassigned while count stays equal");
        std::cout << "Sequential access qualification: all 12 checks passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}

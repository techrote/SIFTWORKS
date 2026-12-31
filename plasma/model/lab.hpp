// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

namespace sift::plasma {
enum class Material : std::uint8_t { Empty, InP, Mask, Film, SiC, GaN, AlGaN, Si, Count };
constexpr unsigned material_count = static_cast<unsigned>(Material::Count);
using Counts = std::array<std::uint64_t, material_count>;
enum class Operation : unsigned { Etch, Deposit };
struct Section {
    int width = 0, height = 0;
    std::string specimen;
    std::vector<Material> cells;
    // Optional aligned severity plane: empty means no damage state. 0..255 is normalized, not physical depth.
    std::vector<std::uint8_t> damage{};
    bool valid() const;
    bool inside(int x, int y) const;
    Material at(int x, int y) const;
    std::uint8_t damageAt(int x, int y) const;
    Counts count() const;
    bool operator==(const Section&) const = default;
};
Section inpRidge(); // reference specimen; y increases into the sample
struct Controls {
    Operation operation = Operation::Etch;
    unsigned source = 70, bias = 75, spread = 20; // all normalized [0,100]
    bool valid() const;
    bool operator==(const Controls&) const = default;
};
struct SourceProfile {
    unsigned packetsPerStep = 120; // at full normalized source, one packet = one cell-equivalent
    unsigned directFraction = 75, directSpread = 15, neutralSpread = 80; // percentages
    int tilt = 0; // normalized slope offset, [-100,100], positive right
    std::array<unsigned, material_count> etchYield{0, 75, 0, 35, 30, 55, 40, 65};
    // Nonnegative normalized bonus scaled by actual local damage severity.
    std::array<unsigned, material_count> damageBonus{};
    unsigned depositYield = 75;
    Material depositMaterial = Material::Film;
    bool valid() const;
    bool operator==(const SourceProfile&) const = default;
};
SourceProfile referenceProfile(const Controls& c);
// Optional toy directional launch weights per section column. Entries are left, normal, right.
using LaunchColumns = std::vector<std::array<std::uint64_t,3>>;
struct Ledger {
    std::uint64_t emittedEtch = 0, emittedFilm = 0;
    std::uint64_t acceptedEtch = 0, acceptedFilm = 0;
    std::uint64_t escaped = 0, blocked = 0, rejected = 0;
    Counts removed{}, added{};
    bool operator==(const Ledger&) const = default;
};
struct Delta {
    std::uint64_t emitted = 0, etched = 0, deposited = 0, escaped = 0, blocked = 0, rejected = 0;
};
struct HistoryEntry {
    Controls controls;
    SourceProfile profile;
    Delta delta;
    bool surfaceCommit=false;
    std::uint64_t emittedA=0, activatedA=0;
    unsigned nanoShape=0; // 0 ordinary, 1 axial, 2 fanned
    unsigned beamState=0; // 1..20 encodes virtual aim and target state
};
struct Diagnostics {
    Counts occupancy{}, removed{}, added{};
    unsigned exposedColumns = 0, maxNetRecess = 0, maxNetGrowth = 0;
    std::uint64_t damagedCells=0, severitySum=0, referenceDamagedCells=0, referenceSeveritySum=0;
    unsigned substrateRange=0; // non-mask, non-film top range; excludes coatings
    unsigned surfaceRange=0; // current non-mask top range (cells; not calibrated roughness)
    std::array<std::uint64_t,4> damageDepthBins{}; // relative to original local non-mask material top: 0, 1-2, 3-5, 6+
};
namespace app { class SurfaceTransaction; class Session; }
class Lab {
public:
    explicit Lab(Section reference = inpRidge(), std::uint64_t seed = 20261230,
                 std::uint64_t etchStock = 12000, std::uint64_t filmStock = 12000);
    const Section& section() const { return current_; }
    const Section& reference() const { return reference_; }
    const Controls& controls() const { return controls_; }
    const Ledger& ledger() const { return ledger_; }
    std::uint64_t tick() const { return ticks_; }
    std::uint64_t etchRemaining() const { return etchStock_ - ledger_.emittedEtch; }
    std::uint64_t filmRemaining() const { return filmStock_ - ledger_.emittedFilm; }
    const std::vector<HistoryEntry>& history() const { return history_; }
    std::uint64_t surfaceRemainingA() const;
    std::uint64_t surfaceCycles() const;
    using Revision=std::shared_ptr<const char>;
    Revision revision() const { return identity_.value; }
    bool setControls(Controls c);
    Delta step(); // reference qualitative law, no equipment control
    Delta step(const SourceProfile& profile, const LaunchColumns* field=nullptr); // normalizes packet rate by Controls::source
    void reset(); // restores specimen, ledger, initial seed, history; keeps operator knobs
    Diagnostics diagnostics() const;
    bool balanced() const;
    void save(std::ostream& out) const;
    static Lab load(std::istream& in); // rejects malformed/unbalanced snapshots; no partial mutation
private:
    friend class app::SurfaceTransaction;
    friend class app::Session;
    Delta commitBeam(Revision, const Section&, const Section&, const Delta&, unsigned state);
    Delta commitNano(Revision, const Section&, const Section&, std::uint64_t emitted, unsigned shape);
    // Runtime-only identity: reset, mutation and independent copy cannot reuse a proposal.
    struct Identity {
        Revision value=std::make_shared<const char>(0);
        Identity()=default;
        Identity(const Identity&) {}
        Identity& operator=(const Identity&) {value=std::make_shared<const char>(0);return *this;}
        Identity(Identity&&)=default;
        Identity& operator=(Identity&&)=default;
    } identity_;
    Delta commitSurface(Revision, const Section&, const std::vector<std::size_t>&,
                        std::uint64_t emittedA, std::uint64_t activatedA, std::uint64_t emittedB);
    Section reference_, current_;
    Controls controls_{};
    Ledger ledger_{};
    std::uint64_t ticks_=0, initialSeed_, rng_, etchStock_, filmStock_;
    std::vector<HistoryEntry> history_;
    unsigned draw(unsigned limit);
};
} // namespace sift::plasma

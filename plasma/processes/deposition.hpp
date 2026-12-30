// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace sift::plasma::processes {
// All units are dimensionless model values; no real process settings.
enum class ContinuousDeposition : unsigned { ParallelPlate, InductiveRemote };
struct DepositionPlan { Controls controls; SourceProfile profile; };
DepositionPlan continuousDepositionPlan(ContinuousDeposition, unsigned activity);
Delta stepContinuousDeposition(Lab&, ContinuousDeposition, unsigned activity);

// Coarse surface-site experiment: one next-film cell per reachable unique
// empty cell beside a solid, frozen at cycle start. This is not atomic scale.
enum class SurfacePhase : unsigned { DoseA, PurgeA, DoseB, PurgeB, Complete };
struct SurfaceDose {
    std::uint64_t emitted=0, accepted=0, unused=0;
    bool operator==(const SurfaceDose&) const = default;
};
struct SurfaceSite { std::size_t index=0; unsigned accessDistance=0; };
std::vector<SurfaceSite> accessibleSurfaceSites(const Section&);
class SurfaceCycle {
public:
    SurfaceCycle(Section frozenStart, unsigned accessA, unsigned accessB,
                 std::uint64_t stockA, std::uint64_t stockB);
    SurfacePhase phase() const { return phase_; }
    const Section& start() const { return start_; }
    const std::vector<SurfaceSite>& sites() const { return sites_; }
    std::size_t activated() const { return activated_; }
    std::size_t converted() const { return converted_; }
    std::size_t accessibleA() const { return accessibleA_; }
    std::size_t accessibleB() const { return accessibleB_; }
    std::uint64_t remainingA() const { return remainingA_; }
    std::uint64_t remainingB() const { return remainingB_; }
    const SurfaceDose& ledgerA() const { return ledgerA_; }
    const SurfaceDose& ledgerB() const { return ledgerB_; }
    // Wrong phases throw without mutation. Doses account for oversupply as
    // unused packets, not growth. Purges are abstract bookkeeping boundaries.
    SurfaceDose dose(std::uint64_t requested);
    void endDose();
    void purge();
    bool productiveCycle() const { return phase_==SurfacePhase::Complete && converted_>0; }
    // This is a pure staged proposal, not a canonical Lab mutation. The
    // engine owns the eventual atomic commit, inventory and history binding.
    std::vector<std::size_t> proposedFilmCells() const;
    Section materialize(const Section& matchingStart) const;
private:
    Section start_;
    std::vector<SurfaceSite> sites_;
    SurfacePhase phase_=SurfacePhase::DoseA;
    std::size_t accessibleA_=0,accessibleB_=0,activated_=0,converted_=0;
    std::uint64_t remainingA_,remainingB_;
    SurfaceDose ledgerA_{},ledgerB_{};
};
} // namespace sift::plasma::processes

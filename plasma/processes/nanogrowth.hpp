// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../model/lab.hpp"
#include <cstdint>
#include <vector>
namespace sift::plasma::processes {
// A deliberately qualitative lattice growth game; cells and packets are
// dimensionless. Film is the shared model's placeholder for illustrative ZnO.
struct NanoSeed {
    int x=0,y=0; // anchored in a non-mask specimen cell; growth goes upward
    bool operator==(const NanoSeed&) const = default;
};
enum class NanoShape { Axial, Fanned };
struct NanoLedger {
    std::uint64_t emitted=0, deposited=0, unused=0;
    bool operator==(const NanoLedger&) const = default;
};
struct NanoSiteMetrics {
    unsigned occupied=0, height=0, width=0;
    bool operator==(const NanoSiteMetrics&) const = default;
};
class NanoGrowth {
public:
    NanoGrowth(Section start, std::vector<NanoSeed> seeds, std::uint64_t stock);
    // Bound the work per call in the numerical demonstration. No real units.
    NanoLedger advance(unsigned requested, NanoShape);
    const Section& reference()const{return start_;}
    const Section& section()const{return current_;}
    const std::vector<NanoSeed>& seeds()const{return seeds_;}
    const std::vector<int>& owners()const{return owner_;} // -1 = not newly grown
    const NanoLedger& ledger()const{return ledger_;}
    std::uint64_t remaining()const{return remaining_;}
    std::vector<NanoSiteMetrics> metrics()const;
    bool balanced()const;
private:
    Section start_,current_;
    std::vector<NanoSeed> seeds_;
    std::vector<int> owner_;
    std::vector<unsigned> counts_;
    std::uint64_t initial_=0,remaining_=0;
    std::size_t next_=0;
    NanoLedger ledger_{};
    std::vector<bool> topAccess()const;
    int candidate(std::size_t, NanoShape, const std::vector<bool>&)const;
};
}

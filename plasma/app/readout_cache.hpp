// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/region_layout.hpp"

namespace sift::plasma::app {
// Display-only cache. Strong owning revision tokens avoid address-reuse and
// equal-tick ABA on reset, specimen replacement, or reopening an experiment.
// Do not use this cache to choose operations or authorize model transactions.
class ReadoutCache {
public:
    struct Live {
        Diagnostics diagnostics;
        bool balanced=false;
        std::vector<RegionLayoutPreset> layouts;
    };
    const Live& live(const Session& s) {
        const auto& lab=s.lab();
        const auto token=lab.revision();
        if(!liveKey_ || liveKey_!=token) {
            Live next{lab.diagnostics(),lab.balanced(),processes::referenceLayouts(lab.reference())};
            live_=std::move(next);
            liveKey_=token;
            ++liveBuilds_;
        }
        return live_;
    }
    const std::vector<processes::WorkflowReadout>& workflow(const Session& s) {
        const auto token=s.lab().revision();
        const auto* frozen=s.afterEtch();
        const auto checkpoint=frozen?frozen->revision():Lab::Revision{};
        if(!workflowKey_ || workflowKey_!=token || checkpointKey_!=checkpoint ||
           !sameWindows(regions_,s.regions())) {
            // Compute first. A failure cannot certify mismatched cached rows.
            auto next=s.workflow();
            auto windows=s.regions();
            rows_=std::move(next);
            regions_=std::move(windows);
            workflowKey_=token;
            checkpointKey_=checkpoint;
            ++workflowBuilds_;
        }
        return rows_;
    }
    // Instrumentation is bounded state, not persisted or exposed as a timing
    // promise. Native rendering and the portable host witness share the class.
    std::uint64_t liveBuilds() const {return liveBuilds_;}
    std::uint64_t workflowBuilds() const {return workflowBuilds_;}
private:
    Lab::Revision liveKey_,workflowKey_,checkpointKey_;
    Live live_;
    std::vector<processes::FeatureWindow> regions_;
    std::vector<processes::WorkflowReadout> rows_;
    std::uint64_t liveBuilds_=0,workflowBuilds_=0;
};
} // namespace sift::plasma::app

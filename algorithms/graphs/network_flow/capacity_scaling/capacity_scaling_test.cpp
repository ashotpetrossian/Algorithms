#include "algorithms/graphs/network_flow/capacity_scaling/capacity_scaling.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

using algo::graph::CapacityScaling;

TEST(CapacityScalingTest, UnitCapacityDeltaOneBoundaryRegression) {
    // Regression check for the classic "rem > delta" bug that skips capacity-1 edges at delta=1.
    CapacityScaling unit_net(4);
    unit_net.add_edge(0, 1, 1);
    unit_net.add_edge(1, 3, 1);
    unit_net.add_edge(0, 2, 1);
    unit_net.add_edge(2, 3, 1);
    EXPECT_EQ(unit_net.max_flow(0, 3), 2);

    // Mixed huge + 1-unit capacities: optimal flow requires using the capacity-1 edge at delta=1.
    CapacityScaling mixed(4);
    mixed.add_edge(0, 1, 100);
    mixed.add_edge(1, 3, 100);
    mixed.add_edge(0, 2, 1);
    mixed.add_edge(2, 3, 1);
    EXPECT_EQ(mixed.max_flow(0, 3), 101);
}

TEST(CapacityScalingTest, BackwardResidualCancellationAtLargeDelta) {
    // At delta=16, greedy DFS takes 0->1->2->3 (+16), then MUST traverse backward residual
    // edge 2->1 (rem=16 >= delta) along 0->4->2->1->5->3 (+16) to reach max flow 32.
    CapacityScaling cs(6);
    cs.add_edge(0, 1, 16);
    cs.add_edge(1, 2, 16);
    cs.add_edge(2, 3, 16);
    cs.add_edge(0, 4, 16);
    cs.add_edge(4, 2, 16);
    cs.add_edge(1, 5, 16);
    cs.add_edge(5, 3, 16);

    EXPECT_EQ(cs.max_flow(0, 3), 32);
}

TEST(CapacityScalingTest, AvoidsFordFulkersonBillionStepTrap) {
    const std::int64_t big = 1'000'000'000LL;
    CapacityScaling cs(4);
    cs.add_edge(0, 1, big);
    cs.add_edge(0, 2, big);
    cs.add_edge(1, 2, 1);
    cs.add_edge(1, 3, big);
    cs.add_edge(2, 3, big);

    EXPECT_EQ(cs.max_flow(0, 3), 2 * big);
}

TEST(CapacityScalingTest, AnimatedSixVertexNetworkAndMinCutEquality) {
    CapacityScaling cs(6);
    cs.add_edge(0, 1, 16);
    cs.add_edge(0, 2, 10);
    cs.add_edge(1, 2, 1);
    cs.add_edge(1, 3, 12);
    cs.add_edge(2, 4, 11);
    cs.add_edge(3, 4, 4);
    cs.add_edge(3, 5, 10);
    cs.add_edge(4, 5, 13);

    EXPECT_EQ(cs.max_flow(0, 5), 23);
    EXPECT_EQ(cs.max_flow(5, 0), 0);  // reversed query on DAG
    EXPECT_EQ(cs.max_flow(0, 5), 23); // idempotent re-run

    const auto reach = cs.min_cut_reachable(0);
    EXPECT_EQ(reach, (std::vector<bool>{true, true, false, false, false, false}));

    std::int64_t cut_cap = 0;
    for (std::size_t u = 0; u < cs.num_vertices(); ++u) {
        if (!reach[u]) continue;
        for (const auto& e : cs.graph()[u]) {
            if (e.cap > 0 && !reach[e.to]) {
                cut_cap += e.cap;
            }
        }
    }
    EXPECT_EQ(cut_cap, 23);
}

TEST(CapacityScalingTest, ClrsInt64MaxOverflowResetAndValidation) {
    CapacityScaling clrs(6);
    clrs.add_edge(0, 1, 16); clrs.add_edge(0, 2, 13);
    clrs.add_edge(1, 2, 10); clrs.add_edge(2, 1, 4);
    clrs.add_edge(1, 3, 12); clrs.add_edge(3, 2, 9);
    clrs.add_edge(2, 4, 14); clrs.add_edge(4, 3, 7);
    clrs.add_edge(3, 5, 20); clrs.add_edge(4, 5, 4);
    EXPECT_EQ(clrs.max_flow(0, 5), 23);

    // Exact INT64_MAX (directly exercises std::bit_floor(INT64_MAX) == 2^62 without overflow)
    const std::int64_t max64 = std::numeric_limits<std::int64_t>::max();
    CapacityScaling exact_max(3);
    exact_max.add_edge(0, 1, max64);
    exact_max.add_edge(1, 2, max64);
    EXPECT_EQ(exact_max.max_flow(0, 2), max64);

    // Parallel edges with large 64-bit capacities
    CapacityScaling wide(2);
    const std::int64_t huge = 1'000'000'000'000LL;
    wide.add_edge(0, 1, huge);
    wide.add_edge(0, 1, huge + 7);
    EXPECT_EQ(wide.max_flow(0, 1), 2 * huge + 7);

    // Empty graph (max_cap == 0)
    CapacityScaling empty(3);
    EXPECT_EQ(empty.max_flow(0, 2), 0);

    // Overflow guard resets residual flows cleanly before throwing
    const std::int64_t half_plus = (max64 / 2) + 5;
    CapacityScaling ovf(2);
    ovf.add_edge(0, 1, half_plus);
    ovf.add_edge(0, 1, half_plus);
    EXPECT_THROW((void)ovf.max_flow(0, 1), std::overflow_error);
    for (const auto& e : ovf.graph()[0]) {
        EXPECT_EQ(e.flow, 0);
    }

    // Validation
    CapacityScaling zero(0);
    EXPECT_THROW((void)zero.max_flow(0, 0), std::out_of_range);
    EXPECT_THROW(empty.add_edge(0, 3, 5), std::out_of_range);
    EXPECT_THROW(empty.add_edge(0, 1, -1), std::invalid_argument);
    EXPECT_THROW((void)empty.max_flow(1, 1), std::invalid_argument);
    EXPECT_THROW((void)empty.max_flow(0, 3), std::out_of_range);
    EXPECT_THROW((void)empty.min_cut_reachable(3), std::out_of_range);
}

} // namespace

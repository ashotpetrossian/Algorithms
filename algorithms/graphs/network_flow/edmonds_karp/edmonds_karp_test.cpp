#include "algorithms/graphs/network_flow/edmonds_karp/edmonds_karp.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

using algo::graph::EdmondsKarp;

TEST(EdmondsKarpTest, AvoidsFordFulkersonWorstCaseTrapInTwoAugmentations) {
    // Classic Ford-Fulkerson trap: 1-unit cross-edge between 10^9 capacity diamond sides.
    // Naive DFS can take 2*10^9 augmentations; Edmonds-Karp BFS solves it in 2 hops!
    const std::int64_t big = 1'000'000'000LL;
    EdmondsKarp ek(4);
    ek.add_edge(0, 1, big);
    ek.add_edge(0, 2, big);
    ek.add_edge(1, 2, 1);
    ek.add_edge(1, 3, big);
    ek.add_edge(2, 3, big);

    EXPECT_EQ(ek.max_flow(0, 3), 2 * big);
}

TEST(EdmondsKarpTest, BackwardResidualCancellationInBfs) {
    // BFS #1 picks 3-hop 0->1->2->3 (+1), saturating 1->2.
    // BFS #2 MUST traverse backward residual edge 2->1 along 5-hop 0->4->2->1->5->3 (+1).
    EdmondsKarp ek(6);
    ek.add_edge(0, 1, 1);
    ek.add_edge(1, 2, 1);
    ek.add_edge(2, 3, 1);
    ek.add_edge(0, 4, 1);
    ek.add_edge(4, 2, 1);
    ek.add_edge(1, 5, 1);
    ek.add_edge(5, 3, 1);

    EXPECT_EQ(ek.max_flow(0, 3), 2);
}

TEST(EdmondsKarpTest, SixVertexAnimatedNetworkAndMinCutEquality) {
    EdmondsKarp ek(6);
    ek.add_edge(0, 1, 10);
    ek.add_edge(0, 2, 8);
    ek.add_edge(1, 3, 6);
    ek.add_edge(1, 2, 4);
    ek.add_edge(2, 4, 9);
    ek.add_edge(3, 5, 8);
    ek.add_edge(4, 3, 5);
    ek.add_edge(4, 5, 7);

    EXPECT_EQ(ek.max_flow(0, 5), 15);
    EXPECT_EQ(ek.max_flow(5, 0), 0); // reversed query on DAG
    EXPECT_EQ(ek.max_flow(0, 5), 15); // idempotent re-run

    const auto reach = ek.min_cut_reachable(0);
    EXPECT_EQ(reach, (std::vector<bool>{true, true, true, false, false, false}));

    std::int64_t cut_cap = 0;
    for (std::size_t u = 0; u < ek.num_vertices(); ++u) {
        if (!reach[u]) continue;
        for (const auto& e : ek.graph()[u]) {
            if (e.cap > 0 && !reach[e.to]) {
                cut_cap += e.cap;
            }
        }
    }
    EXPECT_EQ(cut_cap, 15);
}

TEST(EdmondsKarpTest, ClrsInt64MaxOverflowResetAndValidation) {
    EdmondsKarp clrs(6);
    clrs.add_edge(0, 1, 16); clrs.add_edge(0, 2, 13);
    clrs.add_edge(1, 2, 10); clrs.add_edge(2, 1, 4);
    clrs.add_edge(1, 3, 12); clrs.add_edge(3, 2, 9);
    clrs.add_edge(2, 4, 14); clrs.add_edge(4, 3, 7);
    clrs.add_edge(3, 5, 20); clrs.add_edge(4, 5, 4);
    EXPECT_EQ(clrs.max_flow(0, 5), 23);

    EdmondsKarp disc(3);
    disc.add_edge(0, 1, 5);
    EXPECT_EQ(disc.max_flow(0, 2), 0);

    const std::int64_t max64 = std::numeric_limits<std::int64_t>::max();
    EdmondsKarp exact_max(2);
    exact_max.add_edge(0, 1, max64);
    EXPECT_EQ(exact_max.max_flow(0, 1), max64);

    const std::int64_t half_plus = (max64 / 2) + 5;
    EdmondsKarp ovf(2);
    ovf.add_edge(0, 1, half_plus);
    ovf.add_edge(0, 1, half_plus);
    EXPECT_THROW((void)ovf.max_flow(0, 1), std::overflow_error);
    for (const auto& e : ovf.graph()[0]) {
        EXPECT_EQ(e.flow, 0);
    }

    EdmondsKarp empty(0);
    EXPECT_THROW((void)empty.max_flow(0, 0), std::out_of_range);
    EXPECT_THROW(disc.add_edge(0, 3, 1), std::out_of_range);
    EXPECT_THROW(disc.add_edge(0, 1, -5), std::invalid_argument);
    EXPECT_THROW((void)disc.max_flow(1, 1), std::invalid_argument);
    EXPECT_THROW((void)disc.max_flow(0, 3), std::out_of_range);
    EXPECT_THROW((void)disc.min_cut_reachable(3), std::out_of_range);
}

} // namespace

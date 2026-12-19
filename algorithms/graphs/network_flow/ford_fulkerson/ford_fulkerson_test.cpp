#include "algorithms/graphs/network_flow/ford_fulkerson/ford_fulkerson.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

using algo::graph::FordFulkerson;

TEST(FordFulkersonTest, ResidualUndoEdgeRecoversFromSuboptimalDfsPath) {
    // Diamond with cross-edge: greedy DFS pushes 0->1->2->3 (10), then MUST use
    // backward residual edge 2->1 along 0->2->1->3 (10) to achieve optimal flow 20.
    FordFulkerson ff(4);
    ff.add_edge(0, 1, 10);
    ff.add_edge(0, 2, 10);
    ff.add_edge(1, 2, 10);
    ff.add_edge(1, 3, 10);
    ff.add_edge(2, 3, 10);

    EXPECT_EQ(ff.max_flow(0, 3), 20);
    // Idempotent: re-calling max_flow resets flows cleanly and returns the same answer.
    EXPECT_EQ(ff.max_flow(0, 3), 20);
    // Reversed query on directed DAG returns 0 cleanly without corrupting future runs.
    EXPECT_EQ(ff.max_flow(3, 0), 0);
    EXPECT_EQ(ff.max_flow(0, 3), 20);

    const auto reach = ff.min_cut_reachable(0);
    EXPECT_TRUE(reach[0]);
    EXPECT_FALSE(reach[3]);

    // Verify Max-Flow == Min-Cut capacity across (reach -> !reach).
    std::int64_t cut_cap = 0;
    for (std::size_t u = 0; u < ff.num_vertices(); ++u) {
        if (!reach[u]) continue;
        for (const auto& e : ff.graph()[u]) {
            if (e.cap > 0 && !reach[e.to]) {
                cut_cap += e.cap;
            }
        }
    }
    EXPECT_EQ(cut_cap, 20);
}

TEST(FordFulkersonTest, ClassicClrsSixVertexNetworkAndParallelEdges) {
    FordFulkerson ff(6);
    ff.add_edge(0, 1, 16);
    ff.add_edge(0, 2, 13);
    ff.add_edge(1, 2, 10);
    ff.add_edge(2, 1, 4);
    ff.add_edge(1, 3, 12);
    ff.add_edge(3, 2, 9);
    ff.add_edge(2, 4, 14);
    ff.add_edge(4, 3, 7);
    ff.add_edge(3, 5, 20);
    ff.add_edge(4, 5, 4);

    EXPECT_EQ(ff.max_flow(0, 5), 23);

    // Parallel edges accumulate capacity cleanly; zero-cap & self-loops are harmless.
    FordFulkerson par(3);
    par.add_edge(0, 0, 99);
    par.add_edge(0, 1, 0);
    par.add_edge(0, 1, 5);
    par.add_edge(0, 1, 7);
    par.add_edge(1, 2, 20);
    EXPECT_EQ(par.max_flow(0, 2), 12);
}

TEST(FordFulkersonTest, DisconnectedInt64MaxOverflowResetAndValidation) {
    FordFulkerson disc(4);
    disc.add_edge(0, 1, 10);
    disc.add_edge(2, 3, 10);
    EXPECT_EQ(disc.max_flow(0, 3), 0);

    // Exact INT64_MAX flow succeeds without overflow.
    const std::int64_t max64 = std::numeric_limits<std::int64_t>::max();
    FordFulkerson exact_max(3);
    exact_max.add_edge(0, 1, max64);
    exact_max.add_edge(1, 2, max64);
    EXPECT_EQ(exact_max.max_flow(0, 2), max64);

    // Overflow protection resets residual flows cleanly before throwing.
    const std::int64_t half_plus = (max64 / 2) + 10;
    FordFulkerson ovf(2);
    ovf.add_edge(0, 1, half_plus);
    ovf.add_edge(0, 1, half_plus);
    EXPECT_THROW((void)ovf.max_flow(0, 1), std::overflow_error);
    for (const auto& e : ovf.graph()[0]) {
        EXPECT_EQ(e.flow, 0);
    }

    // Zero-vertex graph and bounds/error validation.
    FordFulkerson empty(0);
    EXPECT_THROW((void)empty.max_flow(0, 0), std::out_of_range);
    EXPECT_THROW(disc.add_edge(0, 4, 5), std::out_of_range);
    EXPECT_THROW(disc.add_edge(0, 1, -1), std::invalid_argument);
    EXPECT_THROW((void)disc.max_flow(0, 0), std::invalid_argument);
    EXPECT_THROW((void)disc.max_flow(0, 4), std::out_of_range);
    EXPECT_THROW((void)disc.min_cut_reachable(4), std::out_of_range);
}

} // namespace

#include "tarjan_scc.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {
namespace {

TEST(TarjanSccTest, FindsMultipleCyclesAndReverseTopologicalOrder) {
    // 0<->1<->2 cycle -> 3<->4 cycle -> 5 sink
    const std::vector<std::pair<std::size_t, std::size_t>> edges = {
        {0, 1}, {1, 2}, {2, 0}, {2, 3}, {3, 4}, {4, 3}, {4, 5}
    };
    const auto sccs = tarjan_scc(6, edges);
    ASSERT_EQ(sccs.size(), 3u);
    // Reverse topological order: sink {5} first, then {3, 4}, then {0, 1, 2}.
    EXPECT_EQ(sccs[0], (std::vector<std::size_t>{5}));
    EXPECT_EQ(sccs[1], (std::vector<std::size_t>{3, 4}));
    EXPECT_EQ(sccs[2], (std::vector<std::size_t>{0, 1, 2}));
}

TEST(TarjanSccTest, EmptySingletonSelfLoopsParallelAndDisconnected) {
    EXPECT_TRUE(tarjan_scc(0, {}).empty());
    EXPECT_EQ(tarjan_scc(1, {}), (std::vector<std::vector<std::size_t>>{{0}}));
    EXPECT_EQ(tarjan_scc(1, {{0, 0}}), (std::vector<std::vector<std::size_t>>{{0}}));

    // Self-loops, parallel edges, and an isolated vertex (2).
    const std::vector<std::pair<std::size_t, std::size_t>> edges = {
        {0, 0}, {0, 1}, {0, 1}, {1, 0}, {1, 1}, {3, 4}, {4, 3}
    };
    auto sccs = tarjan_scc(5, edges);
    std::sort(sccs.begin(), sccs.end());
    EXPECT_EQ(sccs, (std::vector<std::vector<std::size_t>>{{0, 1}, {2}, {3, 4}}));
}

TEST(TarjanSccTest, CrossEdgesToPoppedSccsDoNotMergeComponents) {
    // Cross-root cross-edge 2->1 after {0, 1} has already been popped.
    auto cross_root = tarjan_scc(4, {{0, 1}, {1, 0}, {2, 3}, {3, 2}, {2, 1}});
    EXPECT_EQ(cross_root, (std::vector<std::vector<std::size_t>>{{0, 1}, {2, 3}}));

    // Same-DFS-tree cross-edge 2->1 to popped sink {1} with disc[1] < disc[2].
    const std::vector<std::pair<std::size_t, std::size_t>> same_tree_edges = {
        {0, 1}, {0, 2}, {2, 1}, {2, 3}, {3, 2}
    };
    const auto same_tree = tarjan_scc(4, same_tree_edges);
    EXPECT_EQ(same_tree, (std::vector<std::vector<std::size_t>>{{1}, {2, 3}, {0}}));
}

TEST(TarjanSccTest, DagCompleteGraphAndDeepIterativeCycle) {
    const auto dag = tarjan_scc(4, {{0, 1}, {1, 2}, {2, 3}});
    EXPECT_EQ(dag, (std::vector<std::vector<std::size_t>>{{3}, {2}, {1}, {0}}));

    std::vector<std::pair<std::size_t, std::size_t>> k5_edges;
    for (std::size_t u = 0; u < 5; ++u) {
        for (std::size_t v = 0; v < 5; ++v) {
            if (u != v) k5_edges.emplace_back(u, v);
        }
    }
    EXPECT_EQ(tarjan_scc(5, k5_edges), (std::vector<std::vector<std::size_t>>{{0, 1, 2, 3, 4}}));

    // Deep cycle proves iterative DFS handles arbitrary depth without stack overflow.
    constexpr std::size_t kChain = 2500;
    std::vector<std::pair<std::size_t, std::size_t>> cycle_edges;
    cycle_edges.reserve(kChain);
    std::vector<std::size_t> expected_all(kChain);
    for (std::size_t i = 0; i < kChain; ++i) {
        cycle_edges.emplace_back(i, (i + 1) % kChain);
        expected_all[i] = i;
    }
    const auto deep = tarjan_scc(kChain, cycle_edges);
    ASSERT_EQ(deep.size(), 1u);
    EXPECT_EQ(deep[0], expected_all);
}

TEST(TarjanSccTest, ThrowsOnOutOfRangeVertices) {
    EXPECT_THROW((void)tarjan_scc(3, {{0, 3}}), std::out_of_range);
    EXPECT_THROW((void)tarjan_scc(3, {{3, 0}}), std::out_of_range);
    EXPECT_THROW((void)tarjan_scc(0, {{0, 0}}), std::out_of_range);
}

} // namespace
} // namespace algo::graph

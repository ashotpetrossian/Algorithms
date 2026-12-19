#include "articulation_points.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {
namespace {

[[nodiscard]] std::size_t count_components_without(
    std::size_t num_vertices,
    const std::vector<std::pair<std::size_t, std::size_t>>& edges,
    std::size_t removed) {
    std::vector<std::vector<std::size_t>> adj(num_vertices);
    for (const auto& [u, v] : edges) {
        if (u == removed || v == removed || u == v) continue;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    std::vector<bool> visited(num_vertices, false);
    if (removed < num_vertices) {
        visited[removed] = true;
    }

    std::size_t components = 0;
    std::queue<std::size_t> q;
    for (std::size_t start = 0; start < num_vertices; ++start) {
        if (visited[start]) continue;
        ++components;
        visited[start] = true;
        q.push(start);
        while (!q.empty()) {
            const std::size_t u = q.front();
            q.pop();
            for (const std::size_t v : adj[u]) {
                if (!visited[v]) {
                    visited[v] = true;
                    q.push(v);
                }
            }
        }
    }
    return components;
}

[[nodiscard]] std::vector<std::size_t> oracle_articulation_points(
    std::size_t num_vertices,
    const std::vector<std::pair<std::size_t, std::size_t>>& edges) {
    const std::size_t base = count_components_without(num_vertices, edges, num_vertices);
    std::vector<std::size_t> cuts;
    for (std::size_t u = 0; u < num_vertices; ++u) {
        if (count_components_without(num_vertices, edges, u) > base) {
            cuts.push_back(u);
        }
    }
    return cuts;
}

TEST(ArticulationPointsTest, StarGraphEmitsCenterExactlyOnce) {
    // Regression: root with k children must be emitted once, not (k - 1) times.
    const std::vector<std::pair<std::size_t, std::size_t>> star = {
        {0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}
    };
    EXPECT_EQ(find_articulation_points(6, star), (std::vector<std::size_t>{0}));
}

TEST(ArticulationPointsTest, CycleChainAndCompleteGraph) {
    EXPECT_TRUE(find_articulation_points(4, {{0, 1}, {1, 2}, {2, 3}, {3, 0}}).empty());
    EXPECT_EQ(find_articulation_points(5, {{0, 1}, {1, 2}, {2, 3}, {3, 4}}),
              (std::vector<std::size_t>{1, 2, 3}));

    std::vector<std::pair<std::size_t, std::size_t>> k5;
    for (std::size_t i = 0; i < 5; ++i) {
        for (std::size_t j = i + 1; j < 5; ++j) {
            k5.emplace_back(i, j);
        }
    }
    EXPECT_TRUE(find_articulation_points(5, k5).empty());
}

TEST(ArticulationPointsTest, NonRootDeduplicationAndBackEdgeBoundary) {
    // Vertex 2 is non-root and separates two child triangle lobes; must appear once.
    const std::vector<std::pair<std::size_t, std::size_t>> two_lobes = {
        {0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 2}, {2, 5}, {5, 6}, {6, 2}
    };
    EXPECT_EQ(find_articulation_points(7, two_lobes), (std::vector<std::size_t>{1, 2}));

    // Subtle back-edge case: child 4 reaches root 0 (lowering low[1] to 0),
    // while child 2->3 has a back-edge only to 1 (low[2] == disc[1]).
    // Vertex 1 must still be reported because disc[1] (not low[1]) bounds back-edges.
    const std::vector<std::pair<std::size_t, std::size_t>> back_edge_to_cut = {
        {0, 1}, {1, 4}, {4, 0}, {1, 2}, {2, 3}, {3, 1}
    };
    EXPECT_EQ(find_articulation_points(5, back_edge_to_cut), (std::vector<std::size_t>{1}));
}

TEST(ArticulationPointsTest, MultigraphSelfLoopsAndDisconnectedComponents) {
    EXPECT_TRUE(find_articulation_points(0, {}).empty());
    EXPECT_TRUE(find_articulation_points(4, {}).empty());
    EXPECT_TRUE(find_articulation_points(1, {{0, 0}}).empty());
    EXPECT_TRUE(find_articulation_points(2, {{0, 1}, {0, 1}}).empty());

    EXPECT_EQ(find_articulation_points(4, {{0, 1}, {1, 1}, {1, 2}, {1, 2}, {2, 3}}),
              (std::vector<std::size_t>{1, 2}));

    // Bowtie (cut 2) + disconnected chain 5-6-7 (cut 6) + disconnected 2-leaf root 8 (cut 8)
    const std::vector<std::pair<std::size_t, std::size_t>> edges = {
        {0, 1}, {1, 2}, {2, 0}, {2, 3}, {3, 4}, {4, 2},
        {5, 6}, {6, 7},
        {8, 9}, {8, 10}
    };
    EXPECT_EQ(find_articulation_points(11, edges), (std::vector<std::size_t>{2, 6, 8}));
}

TEST(ArticulationPointsTest, DeepChainAvoidsStackOverflow) {
    constexpr std::size_t kN = 3000;
    std::vector<std::pair<std::size_t, std::size_t>> chain;
    chain.reserve(kN - 1);
    for (std::size_t i = 0; i + 1 < kN; ++i) {
        chain.emplace_back(i, i + 1);
    }

    std::vector<std::size_t> expected(kN - 2);
    std::iota(expected.begin(), expected.end(), std::size_t{1});
    EXPECT_EQ(find_articulation_points(kN, chain), expected);
}

TEST(ArticulationPointsTest, MatchesComponentCountingOracleAcrossGraphs) {
    const std::vector<std::pair<std::size_t, std::vector<std::pair<std::size_t, std::size_t>>>> cases = {
        {8, {{0, 1}, {1, 2}, {2, 0}, {1, 3}, {3, 4}, {4, 5}, {5, 3}, {4, 6}, {6, 7}}},
        {9, {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {0, 2}, {2, 4}, {4, 5}, {5, 6}, {6, 4}, {7, 8}}},
        {7, {{0, 1}, {0, 2}, {1, 2}, {0, 3}, {3, 4}, {0, 5}, {5, 6}, {6, 5}, {3, 3}}}
    };
    for (const auto& [n, edges] : cases) {
        EXPECT_EQ(find_articulation_points(n, edges), oracle_articulation_points(n, edges));
    }
}

TEST(ArticulationPointsTest, BoundsValidationThrowsOutOfRange) {
    EXPECT_THROW((void)find_articulation_points(0, {{0, 0}}), std::out_of_range);
    EXPECT_THROW((void)find_articulation_points(3, {{0, 3}}), std::out_of_range);
    EXPECT_THROW((void)find_articulation_points(3, {{3, 0}}), std::out_of_range);
}

} // namespace
} // namespace algo::graph

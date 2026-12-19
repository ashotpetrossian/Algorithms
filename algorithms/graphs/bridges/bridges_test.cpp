#include "bridges.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <queue>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {
namespace {

using Edge = std::pair<std::size_t, std::size_t>;

[[nodiscard]] std::size_t count_components(
    std::size_t n,
    const std::vector<Edge>& edges,
    std::size_t skip_idx) {
    std::vector<std::vector<std::size_t>> adj(n);
    for (std::size_t i = 0; i < edges.size(); ++i) {
        if (i == skip_idx) continue;
        const auto [u, v] = edges[i];
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    std::vector<bool> vis(n, false);
    std::queue<std::size_t> q;
    std::size_t components = 0;
    for (std::size_t s = 0; s < n; ++s) {
        if (vis[s]) continue;
        ++components;
        vis[s] = true;
        q.push(s);
        while (!q.empty()) {
            const std::size_t u = q.front();
            q.pop();
            for (const std::size_t v : adj[u]) {
                if (!vis[v]) {
                    vis[v] = true;
                    q.push(v);
                }
            }
        }
    }
    return components;
}

TEST(BridgesTest, FindsClassicBridgesAndNoneInCycles) {
    // Two triangles connected by a single bridge (2, 3)
    const std::vector<Edge> edges = {
        {0, 1}, {1, 2}, {2, 0}, {2, 3}, {3, 4}, {4, 5}, {5, 3}
    };
    EXPECT_EQ(find_bridges(6, edges), (std::vector<Edge>{{2, 3}}));
    EXPECT_TRUE(find_bridges(4, {{0, 1}, {1, 2}, {2, 3}, {3, 0}}).empty());
    EXPECT_EQ(find_bridges(4, {{0, 1}, {1, 2}, {2, 3}}), (std::vector<Edge>{{0, 1}, {1, 2}, {2, 3}}));
}

TEST(BridgesTest, ParallelEdgesInMultigraphAreNotBridges) {
    // Regression: naive parent-vertex checks falsely report parallel edges as bridges.
    const std::vector<Edge> parallel = {{0, 1}, {0, 1}, {1, 2}};
    EXPECT_EQ(find_bridges(3, parallel), (std::vector<Edge>{{1, 2}}));
    EXPECT_TRUE(find_bridges(2, {{0, 1}, {1, 0}}).empty());
    EXPECT_EQ(
        find_bridges(4, {{0, 1}, {0, 1}, {1, 0}, {1, 2}, {2, 2}, {2, 3}, {3, 2}}),
        (std::vector<Edge>{{1, 2}}));
}

TEST(BridgesTest, ArticulationPointWithoutBridgesAndDisconnectedComponents) {
    // Bowtie graph: vertex 2 is an articulation point, yet no edge is a bridge.
    const std::vector<Edge> bowtie = {
        {0, 1}, {1, 2}, {2, 0}, {2, 3}, {3, 4}, {4, 2}
    };
    EXPECT_TRUE(find_bridges(5, bowtie).empty());

    // Disconnected components with isolated vertices and reversed edges.
    const std::vector<Edge> disconnected = {
        {9, 8}, {8, 7}, {5, 4}, {1, 2}, {2, 3}, {3, 1}
    };
    EXPECT_EQ(
        find_bridges(10, disconnected),
        (std::vector<Edge>{{4, 5}, {7, 8}, {8, 9}}));
}

TEST(BridgesTest, DeepChainDoesNotOverflowIterativeDfs) {
    constexpr std::size_t kNodes = 20000;
    std::vector<Edge> edges;
    std::vector<Edge> expected;
    edges.reserve(kNodes - 1);
    expected.reserve(kNodes - 1);
    for (std::size_t i = 0; i + 1 < kNodes; ++i) {
        edges.emplace_back(i + 1, i);
        expected.emplace_back(i, i + 1);
    }
    EXPECT_EQ(find_bridges(kNodes, edges), expected);
}

TEST(BridgesTest, MatchesBruteForceComponentCountOnRandomMultigraphs) {
    std::mt19937 rng(42);
    std::uniform_int_distribution<std::size_t> n_dist(1, 10);
    std::uniform_int_distribution<std::size_t> m_dist(0, 20);

    for (int trial = 0; trial < 40; ++trial) {
        const std::size_t n = n_dist(rng);
        const std::size_t m = m_dist(rng);
        std::uniform_int_distribution<std::size_t> v_dist(0, n - 1);

        std::vector<Edge> edges;
        edges.reserve(m);
        for (std::size_t i = 0; i < m; ++i) {
            edges.emplace_back(v_dist(rng), v_dist(rng));
        }

        const std::size_t base_components = count_components(n, edges, edges.size());
        std::vector<Edge> expected;
        for (std::size_t i = 0; i < edges.size(); ++i) {
            if (count_components(n, edges, i) > base_components) {
                const auto [u, v] = edges[i];
                expected.emplace_back(std::min(u, v), std::max(u, v));
            }
        }
        std::sort(expected.begin(), expected.end());

        EXPECT_EQ(find_bridges(n, edges), expected);
    }
}

TEST(BridgesTest, EmptySelfLoopAndOutOfRangeValidation) {
    EXPECT_TRUE(find_bridges(0, {}).empty());
    EXPECT_TRUE(find_bridges(1, {{0, 0}}).empty());
    EXPECT_TRUE(find_bridges(2, {{0, 0}}).empty());
    EXPECT_THROW(static_cast<void>(find_bridges(0, {{0, 0}})), std::out_of_range);
    EXPECT_THROW(static_cast<void>(find_bridges(3, {{0, 5}})), std::out_of_range);
    EXPECT_THROW(static_cast<void>(find_bridges(3, {{5, 0}})), std::out_of_range);
}

} // namespace
} // namespace algo::graph

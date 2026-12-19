#include "eulerian_path_cycle.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {
namespace {

using Edge = std::pair<std::size_t, std::size_t>;

void verify_eulerian_trail(const std::vector<Edge>& edges,
                           const std::vector<std::size_t>& path) {
    ASSERT_EQ(path.size(), edges.size() + 1);
    std::map<Edge, std::size_t> expected_counts;
    std::map<Edge, std::size_t> used_counts;
    for (const auto& e : edges) {
        ++expected_counts[e];
    }
    for (std::size_t i = 0; i + 1 < path.size(); ++i) {
        ++used_counts[{path[i], path[i + 1]}];
    }
    EXPECT_EQ(used_counts, expected_counts);
}

TEST(EulerianPathCycleTest, FindsCycleAndPath) {
    // Directed Eulerian cycle across two joined loops
    const std::vector<Edge> cycle_edges = {{0, 1}, {1, 2}, {2, 0}, {1, 3}, {3, 1}};
    const auto cyc = find_directed_eulerian_path(4, cycle_edges);
    ASSERT_TRUE(cyc.has_value());
    EXPECT_TRUE(cyc->is_cycle);
    EXPECT_EQ(cyc->vertices.front(), cyc->vertices.back());
    verify_eulerian_trail(cycle_edges, cyc->vertices);

    // Directed Eulerian path (0 has out-in=+1, 3 has in-out=+1)
    const std::vector<Edge> path_edges = {{0, 1}, {1, 2}, {2, 1}, {1, 3}};
    const auto p = find_directed_eulerian_path(4, path_edges);
    ASSERT_TRUE(p.has_value());
    EXPECT_FALSE(p->is_cycle);
    EXPECT_EQ(p->vertices.front(), 0u);
    EXPECT_EQ(p->vertices.back(), 3u);
    verify_eulerian_trail(path_edges, p->vertices);

    // Directed Eulerian path starting at non-zero vertex (2 -> 1 -> 0)
    const std::vector<Edge> rev_path = {{2, 1}, {1, 0}};
    const auto rp = find_directed_eulerian_path(3, rev_path);
    ASSERT_TRUE(rp.has_value());
    EXPECT_FALSE(rp->is_cycle);
    EXPECT_EQ(rp->vertices, (std::vector<std::size_t>{2, 1, 0}));
}

TEST(EulerianPathCycleTest, HandlesNestedDetoursSelfLoopsMultiEdgesAndIsolatedVertices) {
    // Nested sub-cycle splicing across multiple detour vertices
    const std::vector<Edge> nested = {
        {0, 1}, {1, 2}, {2, 0}, {1, 3}, {3, 4}, {4, 1}, {3, 5}, {5, 3}, {2, 6}, {6, 2}};
    const auto nested_res = find_directed_eulerian_path(7, nested);
    ASSERT_TRUE(nested_res.has_value());
    EXPECT_TRUE(nested_res->is_cycle);
    EXPECT_EQ(nested_res->vertices.front(), nested_res->vertices.back());
    verify_eulerian_trail(nested, nested_res->vertices);

    // Single self-loop
    const auto single_loop = find_directed_eulerian_path(1, {{0, 0}});
    ASSERT_TRUE(single_loop.has_value());
    EXPECT_TRUE(single_loop->is_cycle);
    EXPECT_EQ(single_loop->vertices, (std::vector<std::size_t>{0, 0}));

    // Parallel multi-edges + self-loops + isolated vertices (0 and 4 are isolated)
    const std::vector<Edge> multi = {{1, 1}, {1, 2}, {2, 1}, {1, 2}, {2, 3}, {3, 1}};
    const auto multi_res = find_directed_eulerian_path(5, multi);
    ASSERT_TRUE(multi_res.has_value());
    EXPECT_TRUE(multi_res->is_cycle);
    EXPECT_EQ(multi_res->vertices.front(), multi_res->vertices.back());
    verify_eulerian_trail(multi, multi_res->vertices);
}

TEST(EulerianPathCycleTest, RejectsDisconnectedInvalidDegreesAndHandlesEmptySafely) {
    // Empty graph n == 0 and empty edge set n > 0
    const auto empty_zero = find_directed_eulerian_path(0, {});
    ASSERT_TRUE(empty_zero.has_value());
    EXPECT_TRUE(empty_zero->is_cycle);
    EXPECT_TRUE(empty_zero->vertices.empty());

    const auto empty_non_zero = find_directed_eulerian_path(4, {});
    ASSERT_TRUE(empty_non_zero.has_value());
    EXPECT_TRUE(empty_non_zero->is_cycle);
    EXPECT_EQ(empty_non_zero->vertices, (std::vector<std::size_t>{0}));

    // Disconnected edge components (two cycles, path + cycle, two self-loops)
    EXPECT_FALSE(find_directed_eulerian_path(4, {{0, 1}, {1, 0}, {2, 3}, {3, 2}}).has_value());
    EXPECT_FALSE(find_directed_eulerian_path(4, {{0, 1}, {2, 3}, {3, 2}}).has_value());
    EXPECT_FALSE(find_directed_eulerian_path(2, {{0, 0}, {1, 1}}).has_value());

    // Degree imbalances (excess > 1 or multiple start/end candidates)
    EXPECT_FALSE(find_directed_eulerian_path(3, {{0, 1}, {0, 2}}).has_value());
    EXPECT_FALSE(find_directed_eulerian_path(3, {{1, 0}, {2, 0}}).has_value());
    EXPECT_FALSE(find_directed_eulerian_path(4, {{0, 1}, {2, 3}}).has_value());

    // Out-of-range vertex checks
    EXPECT_THROW((void)find_directed_eulerian_path(2, {{0, 2}}), std::out_of_range);
    EXPECT_THROW((void)find_directed_eulerian_path(2, {{2, 0}}), std::out_of_range);
    EXPECT_THROW((void)find_directed_eulerian_path(0, {{0, 0}}), std::out_of_range);
}

TEST(EulerianPathCycleTest, IterativeStackHandlesDeepEdgeChain) {
    constexpr std::size_t n = 10000;
    std::vector<Edge> chain;
    chain.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        chain.emplace_back(i, i + 1);
    }
    const auto path_res = find_directed_eulerian_path(n + 1, chain);
    ASSERT_TRUE(path_res.has_value());
    EXPECT_FALSE(path_res->is_cycle);
    EXPECT_EQ(path_res->vertices.front(), 0u);
    EXPECT_EQ(path_res->vertices.back(), n);
    ASSERT_EQ(path_res->vertices.size(), n + 1);

    chain.emplace_back(n, 0);
    const auto cyc_res = find_directed_eulerian_path(n + 1, chain);
    ASSERT_TRUE(cyc_res.has_value());
    EXPECT_TRUE(cyc_res->is_cycle);
    EXPECT_EQ(cyc_res->vertices.front(), cyc_res->vertices.back());
    ASSERT_EQ(cyc_res->vertices.size(), n + 2);
}

} // namespace
} // namespace algo::graph

#include "algorithms/graphs/shortest_paths/astar/astar.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

using algo::graph::astar_grid;
using algo::graph::astar_search;
using algo::graph::AStarEdge;
using algo::graph::GridPos;

TEST(AStar, GridShortestPathAroundObstacle) {
    const std::vector<std::vector<int>> grid = {
        {0, 0, 1, 0, 0},
        {0, 0, 1, 0, 0},
        {0, 0, 1, 0, 0},
        {0, 0, 0, 0, 0},
        {0, 0, 1, 0, 0},
    };
    const auto res = astar_grid(grid, {0, 0}, {0, 4});
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res->cost, 10);
    EXPECT_GT(res->expanded_nodes, 0U);
    EXPECT_EQ(res->path.front(), (GridPos{0, 0}));
    EXPECT_EQ(res->path.back(), (GridPos{0, 4}));
    EXPECT_EQ(res->path.size(), 11U);
    for (std::size_t i = 0; i < res->path.size(); ++i) {
        const auto& cell = res->path[i];
        EXPECT_EQ(grid[cell.row][cell.col], 0);
        if (i > 0) {
            const auto& prev = res->path[i - 1];
            const std::size_t dr = (cell.row > prev.row) ? (cell.row - prev.row) : (prev.row - cell.row);
            const std::size_t dc = (cell.col > prev.col) ? (cell.col - prev.col) : (prev.col - cell.col);
            EXPECT_EQ(dr + dc, 1U);
        }
    }
}

TEST(AStar, GridUnreachableAndBlockedEndpoints) {
    const std::vector<std::vector<int>> walled = {
        {0, 1, 0},
        {0, 1, 0},
        {0, 1, 0},
    };
    EXPECT_FALSE(astar_grid(walled, {0, 0}, {2, 2}).has_value());
    EXPECT_FALSE(astar_grid(walled, {0, 1}, {2, 2}).has_value()); // blocked start
    EXPECT_FALSE(astar_grid(walled, {0, 0}, {1, 1}).has_value()); // blocked goal

    const auto trivial = astar_grid(walled, {0, 0}, {0, 0});
    ASSERT_TRUE(trivial.has_value());
    EXPECT_EQ(trivial->cost, 0);
    EXPECT_EQ(trivial->expanded_nodes, 1U);
    EXPECT_EQ(trivial->path, (std::vector<GridPos>{{0, 0}}));

    const auto one_open = astar_grid({{0}}, {0, 0}, {0, 0});
    ASSERT_TRUE(one_open.has_value());
    EXPECT_EQ(one_open->cost, 0);
    EXPECT_EQ(one_open->path, (std::vector<GridPos>{{0, 0}}));
    EXPECT_FALSE(astar_grid({{1}}, {0, 0}, {0, 0}).has_value());
}

TEST(AStar, GraphSearchOptimalWithInconsistentAdmissibleHeuristic) {
    // Admissible but inconsistent heuristic (h(2) = 10, h(1) = 0, edge 2->1 has w = 1 so h(2) > w + h(1)).
    // Node 1 is first popped suboptimally with g = 3; popping node 2 later re-opens 1 with g = 2.
    const std::vector<AStarEdge> edges = {
        {0, 1, 3}, {0, 2, 1}, {2, 1, 1}, {1, 3, 10}
    };
    const std::vector<std::int64_t> h = {0, 0, 10, 0};
    const auto res = astar_search(4, edges, 0, 3, [&](std::size_t v) { return h[v]; }, true);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res->cost, 12);
    EXPECT_EQ(res->path, (std::vector<std::size_t>{0, 2, 1, 3}));
}

TEST(AStar, GraphSearchZeroWeightsCyclesAndDirectedness) {
    // Zero-weight cycle (0 <-> 1) must terminate and choose 0 -> 1 -> 2 (cost 3) over 0 -> 2 (cost 5).
    const std::vector<AStarEdge> zero_cycle_edges = {
        {0, 1, 0}, {1, 0, 0}, {1, 2, 3}, {0, 2, 5}
    };
    const auto zres = astar_search(3, zero_cycle_edges, 0, 2, [](std::size_t) { return 0; }, true);
    ASSERT_TRUE(zres.has_value());
    EXPECT_EQ(zres->cost, 3);
    EXPECT_EQ(zres->path, (std::vector<std::size_t>{0, 1, 2}));

    // Trivial source == target and unreachable target.
    const auto self_res = astar_search(3, zero_cycle_edges, 1, 1, [](std::size_t) { return 0; }, true);
    ASSERT_TRUE(self_res.has_value());
    EXPECT_EQ(self_res->cost, 0);
    EXPECT_EQ(self_res->expanded_nodes, 1U);
    EXPECT_EQ(self_res->path, (std::vector<std::size_t>{1}));

    const std::vector<AStarEdge> one_way = {{1, 0, 2}, {0, 0, 4}};
    EXPECT_FALSE(astar_search(2, one_way, 0, 1, [](std::size_t) { return 0; }, true).has_value());

    const auto undir_res = astar_search(2, one_way, 0, 1, [](std::size_t) { return 0; }, false);
    ASSERT_TRUE(undir_res.has_value());
    EXPECT_EQ(undir_res->cost, 2);
    EXPECT_EQ(undir_res->path, (std::vector<std::size_t>{0, 1}));
}

TEST(AStar, HeuristicExpandsNoMoreNodesThanZeroHeuristicDijkstra) {
    // 10x10 open grid converted to graph; Manhattan heuristic expands strictly fewer nodes than h=0.
    constexpr std::size_t N = 10;
    std::vector<AStarEdge> edges;
    for (std::size_t r = 0; r < N; ++r) {
        for (std::size_t c = 0; c < N; ++c) {
            const std::size_t u = r * N + c;
            if (r + 1 < N) edges.push_back({u, (r + 1) * N + c, 1});
            if (c + 1 < N) edges.push_back({u, r * N + (c + 1), 1});
        }
    }
    const auto zero_res = astar_search(N * N, edges, 0, N * N - 1, [](std::size_t) { return 0; }, false);
    const auto manh_res = astar_search(
        N * N, edges, 0, N * N - 1,
        [](std::size_t u) -> std::int64_t {
            const auto dr = static_cast<std::int64_t>((N - 1) - (u / N));
            const auto dc = static_cast<std::int64_t>((N - 1) - (u % N));
            return dr + dc;
        },
        false);
    ASSERT_TRUE(zero_res.has_value());
    ASSERT_TRUE(manh_res.has_value());
    EXPECT_EQ(manh_res->cost, zero_res->cost);
    EXPECT_LT(manh_res->expanded_nodes, zero_res->expanded_nodes);
}

TEST(AStar, ValidatesBadGridsNegativeWeightsAndBounds) {
    EXPECT_THROW((void)astar_grid({}, {0, 0}, {0, 0}), std::invalid_argument);
    EXPECT_THROW((void)astar_grid({{}}, {0, 0}, {0, 0}), std::invalid_argument);
    EXPECT_THROW((void)astar_grid({{0, 0}, {0}}, {0, 0}, {0, 1}), std::invalid_argument);
    EXPECT_THROW((void)astar_grid({{0, 0}}, {0, 0}, {0, 2}), std::out_of_range);

    constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
    EXPECT_THROW((void)astar_search(0, {}, 0, 0, [](std::size_t) { return 0; }), std::out_of_range);
    EXPECT_THROW((void)astar_search(2, {{0, 2, 1}}, 0, 1, [](std::size_t) { return 0; }), std::out_of_range);
    EXPECT_THROW((void)astar_search(2, {{0, 1, -1}}, 0, 1, [](std::size_t) { return 0; }), std::invalid_argument);
    EXPECT_THROW((void)astar_search(2, {{0, 1, 1}}, 0, 1, [](std::size_t) { return -5; }), std::invalid_argument);
    EXPECT_THROW((void)astar_search(2, {{0, 1, kMax}}, 0, 1, [](std::size_t) { return 0; }), std::overflow_error);
    EXPECT_THROW((void)astar_search(2, {{0, 1, kMax - 1}}, 0, 1, [](std::size_t v) -> std::int64_t { return v == 1 ? 5 : 0; }), std::overflow_error);
    EXPECT_THROW((void)astar_search(2, {{0, 1, 1}}, 0, 1, [](std::size_t) { return std::numeric_limits<std::size_t>::max(); }), std::overflow_error);
    EXPECT_THROW((void)astar_search(2, {}, 0, 2, [](std::size_t) { return 0; }), std::out_of_range);
}

} // namespace

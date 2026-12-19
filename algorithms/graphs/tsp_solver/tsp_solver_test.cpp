#include "tsp_solver.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

namespace algo::graph {
namespace {

void verify_valid_tour(
    std::size_t n,
    const std::vector<TspEdge>& edges,
    std::size_t start,
    bool undirected,
    const TspResult& res) {
    ASSERT_EQ(res.tour.size(), n + 1);
    EXPECT_EQ(res.tour.front(), start);
    EXPECT_EQ(res.tour.back(), start);

    std::vector<bool> seen(n, false);
    for (std::size_t i = 0; i < n; ++i) {
        ASSERT_LT(res.tour[i], n);
        EXPECT_FALSE(seen[res.tour[i]]);
        seen[res.tour[i]] = true;
    }

    if (n <= 1) {
        EXPECT_EQ(res.min_cost, 0);
        return;
    }

    std::int64_t total = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t u = res.tour[i];
        const std::size_t v = res.tour[i + 1];
        bool found_edge = false;
        std::int64_t min_w = 0;
        for (const auto& e : edges) {
            if ((e.u == u && e.v == v) || (undirected && e.u == v && e.v == u)) {
                if (!found_edge || e.weight < min_w) {
                    found_edge = true;
                    min_w = e.weight;
                }
            }
        }
        ASSERT_TRUE(found_edge);
        total += min_w;
    }
    EXPECT_EQ(res.min_cost, total);
}

std::optional<std::int64_t> brute_force_tsp(
    std::size_t n,
    const std::vector<TspEdge>& edges,
    std::size_t start,
    bool undirected) {
    if (n == 0) return std::nullopt;
    if (n == 1) return 0;

    std::vector<std::int64_t> w(n * n, 0);
    std::vector<bool> has(n * n, false);
    for (const auto& e : edges) {
        if (e.u == e.v) continue;
        if (!has[e.u * n + e.v] || e.weight < w[e.u * n + e.v]) {
            has[e.u * n + e.v] = true;
            w[e.u * n + e.v] = e.weight;
        }
        if (undirected && (!has[e.v * n + e.u] || e.weight < w[e.v * n + e.u])) {
            has[e.v * n + e.u] = true;
            w[e.v * n + e.u] = e.weight;
        }
    }

    std::vector<std::size_t> others;
    others.reserve(n - 1);
    for (std::size_t i = 0; i < n; ++i) {
        if (i != start) others.push_back(i);
    }

    std::optional<std::int64_t> best;
    do {
        bool ok = true;
        std::int64_t sum = 0;
        std::size_t prev = start;
        for (std::size_t cur : others) {
            if (!has[prev * n + cur]) {
                ok = false;
                break;
            }
            sum += w[prev * n + cur];
            prev = cur;
        }
        if (ok && has[prev * n + start]) {
            sum += w[prev * n + start];
            if (!best.has_value() || sum < *best) {
                best = sum;
            }
        }
    } while (std::next_permutation(others.begin(), others.end()));

    return best;
}

TEST(TspSolverTest, ClassicFourCityOptimalTourAndCost) {
    // Classic 4-city symmetric TSP: optimal tour 0->1->3->2->0 = 10+25+30+15 = 80
    const std::vector<TspEdge> edges = {
        {0, 1, 10}, {0, 2, 15}, {0, 3, 20},
        {1, 2, 35}, {1, 3, 25}, {2, 3, 30}
    };
    const auto res = solve_tsp(4, edges, 0, true);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res->min_cost, 80);
    verify_valid_tour(4, edges, 0, true, *res);
    const bool expected_tour =
        (res->tour == std::vector<std::size_t>{0, 1, 3, 2, 0}) ||
        (res->tour == std::vector<std::size_t>{0, 2, 3, 1, 0});
    EXPECT_TRUE(expected_tour);
}

TEST(TspSolverTest, HandlesSingleNodeParallelEdgesDirectedAndImpossibleTours) {
    const auto one = solve_tsp(1, {}, 0);
    ASSERT_TRUE(one.has_value());
    EXPECT_EQ(one->min_cost, 0);
    EXPECT_EQ(one->tour, (std::vector<std::size_t>{0, 0}));

    // Self-loops are ignored even for n == 1, while out-of-range edges throw
    const auto one_loop = solve_tsp(1, {{0, 0, -42}}, 0);
    ASSERT_TRUE(one_loop.has_value());
    EXPECT_EQ(one_loop->min_cost, 0);
    EXPECT_EQ(one_loop->tour, (std::vector<std::size_t>{0, 0}));
    EXPECT_THROW((void)solve_tsp(1, {{0, 1, 5}}, 0), std::out_of_range);

    // Parallel edge with smaller weight must win regardless of insertion order; self-loops ignored
    const auto par1 = solve_tsp(3, {{0, 0, -100}, {0, 1, 50}, {0, 1, 5}, {1, 2, 6}, {2, 0, 7}}, 0, true);
    ASSERT_TRUE(par1.has_value());
    EXPECT_EQ(par1->min_cost, 18);
    const auto par2 = solve_tsp(3, {{0, 1, 5}, {0, 1, 50}, {1, 2, 6}, {2, 0, 7}}, 0, true);
    ASSERT_TRUE(par2.has_value());
    EXPECT_EQ(par2->min_cost, 18);

    // Directed asymmetric TSP
    const std::vector<TspEdge> dir_edges = {{0, 1, 2}, {1, 2, 3}, {2, 0, 4}, {0, 2, 100}};
    const auto dir = solve_tsp(3, dir_edges, 0, false);
    ASSERT_TRUE(dir.has_value());
    EXPECT_EQ(dir->min_cost, 9);
    EXPECT_EQ(dir->tour, (std::vector<std::size_t>{0, 1, 2, 0}));

    // Directed missing return edge for n == 2 -> no valid tour
    EXPECT_FALSE(solve_tsp(2, {{0, 1, 5}}, 0, false).has_value());

    // Disconnected graph -> no valid tour (even with negative edge weights on existing edges)
    EXPECT_FALSE(solve_tsp(4, {{0, 1, -5}, {1, 2, -5}}, 0, true).has_value());
    EXPECT_FALSE(solve_tsp(0, {}).has_value());
    EXPECT_THROW((void)solve_tsp(0, {{0, 0, 1}}), std::out_of_range);
    EXPECT_THROW((void)solve_tsp(21, {}), std::invalid_argument);
    EXPECT_THROW((void)solve_tsp(3, {}, 3), std::out_of_range);
    EXPECT_THROW((void)solve_tsp(3, {{0, 3, 1}}, 0), std::out_of_range);
}

TEST(TspSolverTest, LargeWeightsNegativeValidToursAndNonZeroStart) {
    // Tour cost >= 2^60 must not collide with any infinity sentinel
    const std::int64_t big = 400'000'000'000'000'000LL; // 4e17; 3 * 4e17 = 1.2e18 > 2^60
    const std::vector<TspEdge> big_edges = {{0, 1, big}, {1, 2, big}, {2, 0, big}};
    const auto big_res = solve_tsp(3, big_edges, 1, true);
    ASSERT_TRUE(big_res.has_value());
    EXPECT_EQ(big_res->min_cost, 3 * big);
    verify_valid_tour(3, big_edges, 1, true, *big_res);

    // Valid tour with negative edge weights and non-zero start
    const std::vector<TspEdge> neg_edges = {{0, 1, -10}, {1, 2, -20}, {2, 0, 5}};
    const auto neg_res = solve_tsp(3, neg_edges, 2, false);
    ASSERT_TRUE(neg_res.has_value());
    EXPECT_EQ(neg_res->min_cost, -25);
    EXPECT_EQ(neg_res->tour, (std::vector<std::size_t>{2, 0, 1, 2}));

    // Overflowing tour (both intermediate and closing edge) throws std::overflow_error
    const std::int64_t huge = std::numeric_limits<std::int64_t>::max() / 2 + 100;
    EXPECT_THROW((void)solve_tsp(3, {{0, 1, huge}, {1, 2, huge}, {2, 0, huge}}, 0, true), std::overflow_error);

    const std::int64_t third_max = std::numeric_limits<std::int64_t>::max() / 3 + 100;
    EXPECT_THROW((void)solve_tsp(3, {{0, 1, third_max}, {1, 2, third_max}, {2, 0, third_max}}, 0, true), std::overflow_error);

    const std::int64_t neg_huge = std::numeric_limits<std::int64_t>::min() / 2 - 100;
    EXPECT_THROW((void)solve_tsp(3, {{0, 1, neg_huge}, {1, 2, neg_huge}, {2, 0, neg_huge}}, 0, true), std::overflow_error);
}

TEST(TspSolverTest, MatchesBruteForceAcrossDirectedUndirectedAndStarts) {
    const std::vector<TspEdge> graph5 = {
        {0, 1, 7},  {1, 0, 12}, {0, 2, 3},  {2, 0, 9},
        {0, 3, -4}, {3, 4, 8},  {4, 0, 6},  {1, 2, 5},
        {2, 3, 2},  {3, 1, 4},  {1, 4, 15}, {4, 2, -1},
        {2, 4, 11}, {4, 1, 3},  {3, 0, 10}
    };

    for (bool undirected : {true, false}) {
        for (std::size_t start = 0; start < 5; ++start) {
            const auto expected = brute_force_tsp(5, graph5, start, undirected);
            const auto actual = solve_tsp(5, graph5, start, undirected);
            ASSERT_EQ(actual.has_value(), expected.has_value());
            if (expected.has_value()) {
                EXPECT_EQ(actual->min_cost, *expected);
                verify_valid_tour(5, graph5, start, undirected, *actual);
            }
        }
    }

    // Sparse 4-city directed graph with only one valid cycle 2->0->3->1->2
    const std::vector<TspEdge> sparse4 = {
        {2, 0, 4}, {0, 3, -2}, {3, 1, 7}, {1, 2, 1}, {0, 1, 50}, {3, 2, 50}
    };
    for (std::size_t start = 0; start < 4; ++start) {
        const auto expected = brute_force_tsp(4, sparse4, start, false);
        const auto actual = solve_tsp(4, sparse4, start, false);
        ASSERT_EQ(actual.has_value(), expected.has_value());
        ASSERT_TRUE(actual.has_value());
        EXPECT_EQ(actual->min_cost, 10);
        verify_valid_tour(4, sparse4, start, false, *actual);
    }
}

} // namespace
} // namespace algo::graph

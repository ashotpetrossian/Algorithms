#include "algorithms/graphs/network_flow/capacity_scaling/capacity_scaling.hpp"
#include "algorithms/graphs/network_flow/dinic/dinic.hpp"
#include "algorithms/graphs/network_flow/edmonds_karp/edmonds_karp.hpp"
#include "algorithms/graphs/network_flow/ford_fulkerson/ford_fulkerson.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

using algo::graph::CapacityScaling;
using algo::graph::Dinic;
using algo::graph::EdmondsKarp;
using algo::graph::FordFulkerson;
using algo::graph::OwlHole;
using algo::graph::Point2D;
using algo::graph::solve_mice_and_owls;

TEST(DinicTest, AnimatedMultiPhaseLevelGraphAndMinCut) {
    Dinic d(6);
    d.add_edge(0, 1, 10);
    d.add_edge(0, 2, 10);
    d.add_edge(1, 2, 2);
    d.add_edge(1, 3, 4);
    d.add_edge(1, 4, 8);
    d.add_edge(2, 4, 9);
    d.add_edge(3, 5, 10);
    d.add_edge(4, 3, 6);
    d.add_edge(4, 5, 10);

    EXPECT_EQ(d.max_flow(0, 5), 19);
    EXPECT_EQ(d.max_flow(5, 0), 0);  // reversed query on DAG
    EXPECT_EQ(d.max_flow(0, 5), 19); // idempotent re-run

    const auto reach = d.min_cut_reachable(0);
    EXPECT_EQ(reach, (std::vector<bool>{true, false, true, false, false, false}));

    std::int64_t cut_cap = 0;
    for (std::size_t u = 0; u < d.num_vertices(); ++u) {
        if (!reach[u]) continue;
        for (const auto& e : d.graph()[u]) {
            if (e.cap > 0 && !reach[e.to]) {
                cut_cap += e.cap;
            }
        }
    }
    EXPECT_EQ(cut_cap, 19);
}

TEST(DinicTest, ClrsTrapAndFourWayRandomizedCrossCheck) {
    // Classic CLRS 6-vertex network = 23
    Dinic clrs(6);
    clrs.add_edge(0, 1, 16); clrs.add_edge(0, 2, 13);
    clrs.add_edge(1, 2, 10); clrs.add_edge(2, 1, 4);
    clrs.add_edge(1, 3, 12); clrs.add_edge(3, 2, 9);
    clrs.add_edge(2, 4, 14); clrs.add_edge(4, 3, 7);
    clrs.add_edge(3, 5, 20); clrs.add_edge(4, 5, 4);
    EXPECT_EQ(clrs.max_flow(0, 5), 23);

    // Ford-Fulkerson 10^9 trap solved in 1 blocking-flow phase!
    const std::int64_t big = 1'000'000'000LL;
    Dinic trap(4);
    trap.add_edge(0, 1, big);
    trap.add_edge(0, 2, big);
    trap.add_edge(1, 2, 1);
    trap.add_edge(1, 3, big);
    trap.add_edge(2, 3, big);
    EXPECT_EQ(trap.max_flow(0, 3), 2 * big);

    // Deterministic 4-way cross-check across all 4 flow solvers on 20 random cyclic graphs
    std::mt19937 rng(20260419U);
    for (int trial = 0; trial < 20; ++trial) {
        const std::size_t n = 4 + static_cast<std::size_t>(rng() % 7);
        const std::size_t m = 5 + static_cast<std::size_t>(rng() % 20);
        const std::size_t s = static_cast<std::size_t>(rng() % n);
        std::size_t t = static_cast<std::size_t>(rng() % n);
        if (t == s) {
            t = (s + 1) % n;
        }

        FordFulkerson ff(n);
        EdmondsKarp ek(n);
        CapacityScaling cs(n);
        Dinic dn(n);

        for (std::size_t i = 0; i < m; ++i) {
            const std::size_t u = static_cast<std::size_t>(rng() % n);
            const std::size_t v = static_cast<std::size_t>(rng() % n);
            const std::int64_t c = static_cast<std::int64_t>(rng() % 25);
            ff.add_edge(u, v, c);
            ek.add_edge(u, v, c);
            cs.add_edge(u, v, c);
            dn.add_edge(u, v, c);
        }

        const std::int64_t f_ff = ff.max_flow(s, t);
        const std::int64_t f_ek = ek.max_flow(s, t);
        const std::int64_t f_cs = cs.max_flow(s, t);
        const std::int64_t f_dn = dn.max_flow(s, t);

        EXPECT_EQ(f_dn, f_ff);
        EXPECT_EQ(f_dn, f_ek);
        EXPECT_EQ(f_dn, f_cs);

        // Verify flow conservation, capacity bounds, and Max-Flow == Min-Cut on Dinic
        std::vector<std::int64_t> net(n, 0);
        for (std::size_t u = 0; u < n; ++u) {
            for (const auto& e : dn.graph()[u]) {
                EXPECT_LE(e.flow, e.cap);
                if (e.cap > 0) {
                    EXPECT_GE(e.flow, 0);
                    net[u] += e.flow;
                    net[e.to] -= e.flow;
                }
            }
        }
        EXPECT_EQ(net[s], f_dn);
        EXPECT_EQ(net[t], -f_dn);
        for (std::size_t u = 0; u < n; ++u) {
            if (u != s && u != t) {
                EXPECT_EQ(net[u], 0);
            }
        }

        const auto reach = dn.min_cut_reachable(s);
        std::int64_t cut_cap = 0;
        for (std::size_t u = 0; u < n; ++u) {
            if (!reach[u]) continue;
            for (const auto& e : dn.graph()[u]) {
                if (e.cap > 0 && !reach[e.to]) {
                    cut_cap += e.cap;
                }
            }
        }
        EXPECT_EQ(cut_cap, f_dn);
    }
}

TEST(DinicTest, MiceAndOwlsBipartiteMatching) {
    // Classic Mice & Owls example (6 mice, 3 holes, radius = 3 -> max 4 safe mice)
    const std::vector<Point2D> mice = {
        {1, 0}, {0, 1}, {8, 1}, {12, 0}, {12, 4}, {15, 5},
    };
    const std::vector<OwlHole> holes = {
        {{1, 1}, 1},
        {{10, 2}, 2},
        {{14, 5}, 1},
    };
    EXPECT_EQ(solve_mice_and_owls(mice, holes, 3), 4);

    // Genuine rerouting augmentation + 3-4-5 boundary:
    // Mouse 0 at (6,0) reaches BOTH holes (3,4) and (9,4) and greedily claims hole 0 first;
    // Mouse 1 at (0,0) only reaches hole 0 (3,4), forcing backward residual edge hole0 -> mouse0 -> hole1!
    const std::vector<Point2D> reroute_mice = {{6, 0}, {0, 0}};
    const std::vector<OwlHole> reroute_holes = {{{3, 4}, 1}, {{9, 4}, 1}};
    EXPECT_EQ(solve_mice_and_owls(reroute_mice, reroute_holes, 5), 2);
    EXPECT_EQ(solve_mice_and_owls(reroute_mice, reroute_holes, 4), 0);

    // Zero-capacity holes must not shelter any mice
    EXPECT_EQ(solve_mice_and_owls({{0, 0}}, {{{0, 0}, 0}}, 10), 0);

    // Large 64-bit coordinates & INT64_MIN/INT64_MAX extremes (overflow-free 128-bit distance)
    const std::int64_t big = 10'000'000'000LL;
    EXPECT_EQ(solve_mice_and_owls({{0, 0}}, {{{3 * big, 4 * big}, 1}}, 5 * big), 1);
    EXPECT_EQ(solve_mice_and_owls({{0, 0}}, {{{3 * big, 4 * big}, 1}}, 5 * big - 1), 0);

    const std::int64_t min64 = std::numeric_limits<std::int64_t>::min();
    const std::int64_t max64 = std::numeric_limits<std::int64_t>::max();
    EXPECT_EQ(solve_mice_and_owls({{min64, 0}}, {{{max64, 0}, 1}}, max64), 0); // diff = 2^64-1 > INT64_MAX
    EXPECT_EQ(solve_mice_and_owls({{min64, min64}}, {{{min64, min64}, 1}}, max64), 1);

    // Radius 0 (exact coincidence), empty inputs, and validation errors
    EXPECT_EQ(solve_mice_and_owls({{2, 2}, {2, 3}}, {{{2, 2}, 2}}, 0), 1);
    EXPECT_EQ(solve_mice_and_owls({}, holes, 3), 0);
    EXPECT_EQ(solve_mice_and_owls(mice, {}, 3), 0);
    EXPECT_THROW((void)solve_mice_and_owls(mice, holes, -1), std::invalid_argument);
    EXPECT_THROW((void)solve_mice_and_owls(mice, {{{0, 0}, -2}}, 3), std::invalid_argument);
}

TEST(DinicTest, DisconnectedInt64MaxOverflowResetAndValidation) {
    Dinic d(3);
    d.add_edge(0, 1, 7);
    EXPECT_EQ(d.max_flow(0, 2), 0);

    const std::int64_t max64 = std::numeric_limits<std::int64_t>::max();
    Dinic exact_max(2);
    exact_max.add_edge(0, 1, max64);
    EXPECT_EQ(exact_max.max_flow(0, 1), max64);

    const std::int64_t half_plus = (max64 / 2) + 5;
    Dinic ovf(2);
    ovf.add_edge(0, 1, half_plus);
    ovf.add_edge(0, 1, half_plus);
    EXPECT_THROW((void)ovf.max_flow(0, 1), std::overflow_error);
    for (const auto& e : ovf.graph()[0]) {
        EXPECT_EQ(e.flow, 0);
    }

    Dinic empty(0);
    EXPECT_THROW((void)empty.max_flow(0, 0), std::out_of_range);
    EXPECT_THROW(d.add_edge(0, 3, 1), std::out_of_range);
    EXPECT_THROW(d.add_edge(0, 1, -1), std::invalid_argument);
    EXPECT_THROW((void)d.max_flow(2, 2), std::invalid_argument);
    EXPECT_THROW((void)d.max_flow(0, 3), std::out_of_range);
    EXPECT_THROW((void)d.min_cut_reachable(3), std::out_of_range);
}

} // namespace

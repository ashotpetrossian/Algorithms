#include "floyd_warshall.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace algo::graph {
namespace {

TEST(FloydWarshallTest, ShortestPathsWithNegativeEdgesAndNoNegativeCycles) {
    const std::vector<WeightedEdge> edges = {
        {0, 1, 3}, {0, 3, 7}, {1, 0, 8}, {1, 2, 2}, {2, 0, 5}, {2, 3, 1}, {3, 0, 2}, {2, 1, -1}
    };
    FloydWarshall fw(4, edges);
    EXPECT_FALSE(fw.has_negative_cycle());
    EXPECT_EQ(fw.distance(0, 2), 5);
    EXPECT_EQ(fw.distance(0, 3), 6);

    const auto p = fw.reconstruct_path(0, 3);
    EXPECT_EQ(p.status, PathStatus::Found);
    EXPECT_EQ(p.distance, 6);
    EXPECT_EQ(p.vertices, (std::vector<std::size_t>{0, 1, 2, 3}));
}

TEST(FloydWarshallTest, PropagatesNegativeCyclesWithoutSignedUnderflow) {
    // Regression: old code added INT_MIN + (-5), underflowing to positive and failing propagation!
    // Cycle 0->1(-1)->0(-1), plus edge 1->2(-5) and isolated node 3.
    const std::vector<WeightedEdge> edges = {
        {0, 1, -1}, {1, 0, -1}, {1, 2, -5}
    };
    FloydWarshall fw(4, edges);
    EXPECT_TRUE(fw.has_negative_cycle());
    EXPECT_EQ(fw.distance(0, 0), FloydWarshall::kNegInf);
    EXPECT_EQ(fw.distance(0, 2), FloydWarshall::kNegInf);
    EXPECT_EQ(fw.distance(1, 2), FloydWarshall::kNegInf);
    EXPECT_EQ(fw.distance(0, 3), FloydWarshall::kInf);

    // Regression: reconstruct_path(0, 0) must report NegativeCycle, NOT {0}!
    EXPECT_EQ(fw.reconstruct_path(0, 0).status, PathStatus::NegativeCycle);
    EXPECT_EQ(fw.reconstruct_path(0, 2).status, PathStatus::NegativeCycle);
    EXPECT_EQ(fw.reconstruct_path(0, 3).status, PathStatus::Unreachable);
    EXPECT_EQ(fw.reconstruct_path(3, 3).status, PathStatus::Found);
}

TEST(FloydWarshallTest, ValidatesBoundsAndLargeNegativeNonCycles) {
    EXPECT_THROW(FloydWarshall(3, {{0, 3, 1}}), std::out_of_range);
    EXPECT_THROW(FloydWarshall(2, {{0, 1, FloydWarshall::kInf}}), std::invalid_argument);
    EXPECT_THROW(FloydWarshall(2, {{0, 1, FloydWarshall::kNegInf}}), std::invalid_argument);
    EXPECT_THROW(FloydWarshall(2, {{0, 1, std::numeric_limits<std::int64_t>::min()}}), std::invalid_argument);

    // Regression: two large negative edges without a cycle must NOT falsely report NegativeCycle.
    const std::int64_t half_neg = -(1LL << 59);
    FloydWarshall large_neg(3, {{0, 1, half_neg}, {1, 2, half_neg}});
    EXPECT_FALSE(large_neg.has_negative_cycle());
    EXPECT_EQ(large_neg.reconstruct_path(0, 2).status, PathStatus::Found);

    FloydWarshall fw(2, {});
    EXPECT_THROW(static_cast<void>(fw.distance(0, 2)), std::out_of_range);
    EXPECT_THROW(static_cast<void>(fw.reconstruct_path(2, 0)), std::out_of_range);
}

TEST(FloydWarshallTest, AllPairsInvariantsAndNegativeEdgeRelaxation) {
    // 4-vertex directed graph with negative edge 3 -> 1 (-2) and no negative cycle.
    const std::vector<WeightedEdge> edges = {
        {0, 1, 3}, {0, 3, 9}, {1, 2, 4}, {2, 0, 2}, {2, 3, 1}, {3, 1, -2}
    };
    FloydWarshall fw(4, edges);
    ASSERT_FALSE(fw.has_negative_cycle());

    const std::vector<std::vector<std::int64_t>> expected = {
        {0, 3, 7, 8},
        {6, 0, 4, 5},
        {2, -1, 0, 1},
        {4, -2, 2, 0},
    };
    for (std::size_t i = 0; i < 4; ++i) {
        for (std::size_t j = 0; j < 4; ++j) {
            EXPECT_EQ(fw.distance(i, j), expected[i][j]);
            const auto p = fw.reconstruct_path(i, j);
            EXPECT_EQ(p.status, PathStatus::Found);
            EXPECT_EQ(p.distance, expected[i][j]);
            ASSERT_FALSE(p.vertices.empty());
            EXPECT_EQ(p.vertices.front(), i);
            EXPECT_EQ(p.vertices.back(), j);
            for (std::size_t k = 0; k < 4; ++k) {
                EXPECT_LE(fw.distance(i, j), fw.distance(i, k) + fw.distance(k, j));
            }
        }
    }

    EXPECT_EQ(fw.reconstruct_path(0, 3).vertices, (std::vector<std::size_t>{0, 1, 2, 3}));
    EXPECT_EQ(fw.reconstruct_path(2, 1).vertices, (std::vector<std::size_t>{2, 3, 1}));
    EXPECT_EQ(fw.reconstruct_path(3, 0).vertices, (std::vector<std::size_t>{3, 1, 2, 0}));
}

TEST(FloydWarshallTest, HandlesEmptySingleVertexParallelEdgesAndZeroWeightCycle) {
    FloydWarshall empty(0, {});
    EXPECT_EQ(empty.num_vertices(), 0U);
    EXPECT_FALSE(empty.has_negative_cycle());
    EXPECT_THROW(static_cast<void>(empty.distance(0, 0)), std::out_of_range);
    EXPECT_THROW(static_cast<void>(empty.reconstruct_path(0, 0)), std::out_of_range);

    FloydWarshall single_pos(1, {{0, 0, 5}});
    EXPECT_FALSE(single_pos.has_negative_cycle());
    EXPECT_EQ(single_pos.distance(0, 0), 0);
    const auto p_pos = single_pos.reconstruct_path(0, 0);
    EXPECT_EQ(p_pos.status, PathStatus::Found);
    EXPECT_EQ(p_pos.distance, 0);
    EXPECT_EQ(p_pos.vertices, (std::vector<std::size_t>{0}));

    FloydWarshall single_neg(1, {{0, 0, -2}});
    EXPECT_TRUE(single_neg.has_negative_cycle());
    EXPECT_EQ(single_neg.distance(0, 0), FloydWarshall::kNegInf);
    EXPECT_EQ(single_neg.reconstruct_path(0, 0).status, PathStatus::NegativeCycle);

    // Parallel edges select the minimum weight; zero-weight cycle 0 <-> 1 is valid and not negative.
    FloydWarshall parallel_zero(3, {{0, 1, 10}, {0, 1, 2}, {0, 1, 7}, {1, 0, -2}, {1, 2, 3}});
    EXPECT_FALSE(parallel_zero.has_negative_cycle());
    EXPECT_EQ(parallel_zero.distance(0, 0), 0);
    EXPECT_EQ(parallel_zero.distance(0, 2), 5);
    EXPECT_EQ(parallel_zero.distance(1, 0), -2);
    EXPECT_EQ(parallel_zero.distance(2, 0), FloydWarshall::kInf);

    const auto p_02 = parallel_zero.reconstruct_path(0, 2);
    EXPECT_EQ(p_02.status, PathStatus::Found);
    EXPECT_EQ(p_02.distance, 5);
    EXPECT_EQ(p_02.vertices, (std::vector<std::size_t>{0, 1, 2}));
    EXPECT_EQ(parallel_zero.reconstruct_path(2, 0).status, PathStatus::Unreachable);
}

TEST(FloydWarshallTest, PropagatesNegativeCycleAcrossBridgesWhilePreservingUnaffectedPairs) {
    // 0 -> (1 <-> 2 negative cycle) -> 3, plus independent edge 4 -> 5.
    const std::vector<WeightedEdge> edges = {
        {0, 1, 4}, {1, 2, -2}, {2, 1, -1}, {2, 3, 5}, {4, 5, 7}
    };
    FloydWarshall fw(6, edges);
    EXPECT_TRUE(fw.has_negative_cycle());

    EXPECT_EQ(fw.distance(0, 3), FloydWarshall::kNegInf);
    EXPECT_EQ(fw.distance(0, 1), FloydWarshall::kNegInf);
    EXPECT_EQ(fw.distance(2, 3), FloydWarshall::kNegInf);
    EXPECT_EQ(fw.reconstruct_path(0, 3).status, PathStatus::NegativeCycle);

    // Vertices that cannot both reach and be reached from the cycle keep exact self-distances.
    EXPECT_EQ(fw.distance(0, 0), 0);
    EXPECT_EQ(fw.distance(3, 3), 0);
    EXPECT_EQ(fw.reconstruct_path(0, 0).status, PathStatus::Found);
    EXPECT_EQ(fw.reconstruct_path(3, 3).status, PathStatus::Found);

    // Disconnected component stays completely unaffected.
    EXPECT_EQ(fw.distance(4, 5), 7);
    const auto p_45 = fw.reconstruct_path(4, 5);
    EXPECT_EQ(p_45.status, PathStatus::Found);
    EXPECT_EQ(p_45.distance, 7);
    EXPECT_EQ(p_45.vertices, (std::vector<std::size_t>{4, 5}));
    EXPECT_EQ(fw.reconstruct_path(4, 3).status, PathStatus::Unreachable);
}

} // namespace
} // namespace algo::graph

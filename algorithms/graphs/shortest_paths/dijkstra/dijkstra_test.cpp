#include "algorithms/graphs/shortest_paths/dijkstra/dijkstra.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <optional>
#include <stdexcept>
#include <vector>

namespace {

using algo::graph::dijkstra;
using algo::graph::DijkstraEdge;
using algo::graph::DijkstraResult;

TEST(Dijkstra, DirectedShortestPathsAndReconstruction) {
    // Classic 5-vertex directed weighted graph (triggers stale heap entry for vertex 1).
    const std::vector<DijkstraEdge> edges = {
        {0, 1, 10}, {0, 2, 3}, {1, 2, 1}, {1, 3, 2},
        {2, 1, 4},  {2, 3, 8}, {2, 4, 2}, {3, 4, 7}, {4, 3, 9}
    };
    const auto res = dijkstra(5, edges, 0, true);

    EXPECT_EQ(res.source, std::size_t{0});
    EXPECT_EQ(res.distances, (std::vector<std::int64_t>{0, 7, 3, 9, 5}));
    for (std::size_t v = 0; v < 5; ++v) {
        EXPECT_TRUE(res.is_reachable(v));
    }
    EXPECT_EQ(res.reconstruct_path(0), (std::vector<std::size_t>{0}));
    EXPECT_EQ(res.reconstruct_path(1), (std::vector<std::size_t>{0, 2, 1}));
    EXPECT_EQ(res.reconstruct_path(2), (std::vector<std::size_t>{0, 2}));
    EXPECT_EQ(res.reconstruct_path(3), (std::vector<std::size_t>{0, 2, 1, 3}));
    EXPECT_EQ(res.reconstruct_path(4), (std::vector<std::size_t>{0, 2, 4}));
}

TEST(Dijkstra, UndirectedGraphAndUnreachableComponent) {
    const std::vector<DijkstraEdge> edges = {
        {0, 0, 2}, {0, 1, 10}, {0, 1, 4}, {1, 2, 2}, {0, 2, 10}, {3, 4, 1}
    };
    const auto res = dijkstra(5, edges, 0, false);

    EXPECT_EQ(res.distances[0], 0);
    EXPECT_EQ(res.distances[1], 4);
    EXPECT_EQ(res.distances[2], 6);
    EXPECT_TRUE(res.is_reachable(0));
    EXPECT_TRUE(res.is_reachable(1));
    EXPECT_TRUE(res.is_reachable(2));
    EXPECT_FALSE(res.is_reachable(3));
    EXPECT_FALSE(res.is_reachable(4));
    EXPECT_EQ(res.distances[3], DijkstraResult::kInf);
    EXPECT_EQ(res.distances[4], DijkstraResult::kInf);
    EXPECT_EQ(res.reconstruct_path(3), std::nullopt);
    EXPECT_EQ(res.reconstruct_path(4), std::nullopt);
    EXPECT_EQ(res.reconstruct_path(0), (std::vector<std::size_t>{0}));
    EXPECT_EQ(res.reconstruct_path(1), (std::vector<std::size_t>{0, 1}));
    EXPECT_EQ(res.reconstruct_path(2), (std::vector<std::size_t>{0, 1, 2}));
}

TEST(Dijkstra, ParallelEdgesZeroWeightsAndSelfLoops) {
    const std::vector<DijkstraEdge> edges = {
        {0, 0, 5}, {0, 1, 20}, {0, 1, 0}, {0, 1, 7}, {1, 0, 0}, {1, 2, 0}
    };
    const auto res = dijkstra(3, edges, 0, true);
    EXPECT_EQ(res.distances, (std::vector<std::int64_t>{0, 0, 0}));
    EXPECT_EQ(res.reconstruct_path(2), (std::vector<std::size_t>{0, 1, 2}));
}

TEST(Dijkstra, SingleVertexAndNonZeroSource) {
    const auto single = dijkstra(1, {}, 0, true);
    EXPECT_EQ(single.distances, (std::vector<std::int64_t>{0}));
    EXPECT_EQ(single.parent, (std::vector<std::size_t>{DijkstraResult::kNoParent}));
    EXPECT_EQ(single.reconstruct_path(0), (std::vector<std::size_t>{0}));

    const std::vector<DijkstraEdge> edges = {{2, 0, 1}, {0, 1, 2}, {2, 1, 10}};
    const auto shifted = dijkstra(3, edges, 2, true);
    EXPECT_EQ(shifted.source, std::size_t{2});
    EXPECT_EQ(shifted.distances, (std::vector<std::int64_t>{1, 3, 0}));
    EXPECT_EQ(shifted.reconstruct_path(1), (std::vector<std::size_t>{2, 0, 1}));
}

TEST(Dijkstra, Large64BitWeightsWithoutOverflow) {
    const std::int64_t big = 1'000'000'000'000LL;
    const std::vector<DijkstraEdge> edges = {
        {0, 1, big}, {1, 2, big}, {0, 2, 3 * big}
    };
    const auto res = dijkstra(3, edges, 0, true);
    EXPECT_EQ(res.distances[2], 2 * big);

    // Distance equal to kInf - 1 is the maximum representable shortest path.
    const std::vector<DijkstraEdge> boundary = {
        {0, 1, DijkstraResult::kInf - 5}, {1, 2, 4}
    };
    const auto max_res = dijkstra(3, boundary, 0, true);
    EXPECT_EQ(max_res.distances[2], DijkstraResult::kInf - 1);
}

TEST(Dijkstra, RejectsNegativeWeightsOverflowAndOutOfRangeInputs) {
    EXPECT_THROW((void)dijkstra(2, {{0, 1, -1}}, 0), std::invalid_argument);
    EXPECT_THROW((void)dijkstra(2, {{0, 1, -1}}, 0, false), std::invalid_argument);
    EXPECT_THROW((void)dijkstra(2, {{0, 1, DijkstraResult::kInf}}, 0), std::overflow_error);
    EXPECT_THROW(
        (void)dijkstra(3, {{0, 1, DijkstraResult::kInf - 5}, {1, 2, 5}}, 0),
        std::overflow_error);

    // An edge of weight kInf inside an unreachable component does not overflow any path from source.
    const auto isolated = dijkstra(4, {{0, 1, 1}, {2, 3, DijkstraResult::kInf}}, 0, true);
    EXPECT_EQ(isolated.distances[1], 1);
    EXPECT_FALSE(isolated.is_reachable(2));

    EXPECT_THROW((void)dijkstra(0, {}, 0), std::out_of_range);
    EXPECT_THROW((void)dijkstra(3, {}, 3), std::out_of_range);
    EXPECT_THROW((void)dijkstra(3, {{3, 0, 1}}, 0), std::out_of_range);
    EXPECT_THROW((void)dijkstra(3, {{0, 3, 1}}, 0), std::out_of_range);

    const auto res = dijkstra(2, {{0, 1, 5}}, 0);
    EXPECT_THROW((void)res.is_reachable(2), std::out_of_range);
    EXPECT_THROW((void)res.reconstruct_path(2), std::out_of_range);

    const DijkstraResult bad_cycle{0, {0, 1, 2}, {DijkstraResult::kNoParent, 2, 1}};
    EXPECT_THROW((void)bad_cycle.reconstruct_path(1), std::logic_error);

    const DijkstraResult broken_chain{0, {0, 1}, {DijkstraResult::kNoParent, DijkstraResult::kNoParent}};
    EXPECT_THROW((void)broken_chain.reconstruct_path(1), std::logic_error);
}

} // namespace

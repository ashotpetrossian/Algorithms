#include "hamiltonian_path_cycle.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {
namespace {

void expect_valid_walk(
    std::size_t num_vertices,
    const std::vector<std::pair<std::size_t, std::size_t>>& edges,
    const std::vector<std::size_t>& walk,
    bool is_cycle) {

    const std::size_t expected_len = is_cycle ? (num_vertices + 1) : num_vertices;
    ASSERT_EQ(walk.size(), expected_len);
    if (is_cycle) {
        ASSERT_GE(num_vertices, 3u);
        EXPECT_EQ(walk.front(), walk.back());
    }

    std::vector<bool> seen(num_vertices, false);
    for (std::size_t i = 0; i < num_vertices; ++i) {
        ASSERT_LT(walk[i], num_vertices);
        EXPECT_FALSE(seen[walk[i]]);
        seen[walk[i]] = true;
    }

    std::set<std::pair<std::size_t, std::size_t>> edge_set;
    for (const auto& [u, v] : edges) {
        if (u != v) {
            edge_set.emplace(u, v);
            edge_set.emplace(v, u);
        }
    }
    for (std::size_t i = 0; i + 1 < walk.size(); ++i) {
        EXPECT_TRUE(edge_set.contains({walk[i], walk[i + 1]}));
    }
}

TEST(HamiltonianPathCycleTest, CompleteAndCycleGraphs) {
    // K_5 has 5! = 120 ordered Hamiltonian paths and a Hamiltonian cycle.
    std::vector<std::pair<std::size_t, std::size_t>> k5;
    for (std::size_t i = 0; i < 5; ++i) {
        for (std::size_t j = i + 1; j < 5; ++j) {
            k5.emplace_back(i, j);
        }
    }
    const auto k5_res = analyze_hamiltonian(5, k5);
    EXPECT_EQ(k5_res.directed_path_count, 120u);
    EXPECT_TRUE(k5_res.has_path);
    EXPECT_TRUE(k5_res.has_cycle);
    expect_valid_walk(5, k5, k5_res.sample_path, false);
    expect_valid_walk(5, k5, k5_res.sample_cycle, true);

    // Diamond graph K_4 \ {(1,3)} has 4! - 2*3! = 12 ordered paths and a cycle.
    const std::vector<std::pair<std::size_t, std::size_t>> diamond{{0, 1}, {1, 2}, {2, 3}, {3, 0}, {0, 2}};
    const auto diamond_res = analyze_hamiltonian(4, diamond);
    EXPECT_EQ(diamond_res.directed_path_count, 12u);
    EXPECT_TRUE(diamond_res.has_path);
    EXPECT_TRUE(diamond_res.has_cycle);
    expect_valid_walk(4, diamond, diamond_res.sample_path, false);
    expect_valid_walk(4, diamond, diamond_res.sample_cycle, true);

    // Simple cycle C_5 has 2 * 5 = 10 ordered paths and a cycle.
    const std::vector<std::pair<std::size_t, std::size_t>> c5{{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 0}};
    const auto c5_res = analyze_hamiltonian(5, c5);
    EXPECT_EQ(c5_res.directed_path_count, 10u);
    EXPECT_TRUE(c5_res.has_path);
    EXPECT_TRUE(c5_res.has_cycle);
    expect_valid_walk(5, c5, c5_res.sample_path, false);
    expect_valid_walk(5, c5, c5_res.sample_cycle, true);

    // Smallest simple cycle K_3 (n = 3) has 3! = 6 ordered paths.
    const std::vector<std::pair<std::size_t, std::size_t>> k3{{0, 1}, {1, 2}, {2, 0}};
    const auto k3_res = analyze_hamiltonian(3, k3);
    EXPECT_EQ(k3_res.directed_path_count, 6u);
    EXPECT_TRUE(k3_res.has_path);
    EXPECT_TRUE(k3_res.has_cycle);
    expect_valid_walk(3, k3, k3_res.sample_path, false);
    expect_valid_walk(3, k3, k3_res.sample_cycle, true);
}

TEST(HamiltonianPathCycleTest, TwoNodeEdgeIsNotASimpleCycleAndDuplicateEdgesDeduplicated) {
    // n = 2 has paths 0->1 and 1->0, but never a simple cycle (requires n >= 3).
    // Parallel edges, reversed edges, and self-loops must be deduplicated/ignored.
    const std::vector<std::pair<std::size_t, std::size_t>> k2_edges{{0, 1}, {1, 0}, {0, 1}, {0, 0}, {1, 1}};
    const auto k2 = analyze_hamiltonian(2, k2_edges);
    EXPECT_TRUE(k2.has_path);
    EXPECT_FALSE(k2.has_cycle);
    EXPECT_EQ(k2.directed_path_count, 2u);
    expect_valid_walk(2, k2_edges, k2.sample_path, false);
    EXPECT_TRUE(k2.sample_cycle.empty());

    // Path graph P_4 has 2 ordered Hamiltonian paths and no cycle.
    const std::vector<std::pair<std::size_t, std::size_t>> p4_edges{{0, 1}, {1, 2}, {2, 3}};
    const auto p4 = analyze_hamiltonian(4, p4_edges);
    EXPECT_TRUE(p4.has_path);
    EXPECT_FALSE(p4.has_cycle);
    EXPECT_EQ(p4.directed_path_count, 2u);
    expect_valid_walk(4, p4_edges, p4.sample_path, false);
    EXPECT_TRUE(p4.sample_cycle.empty());

    // Star graph S_4 has no Hamiltonian path or cycle.
    const auto star = analyze_hamiltonian(4, {{0, 1}, {0, 2}, {0, 3}});
    EXPECT_FALSE(star.has_path);
    EXPECT_FALSE(star.has_cycle);
    EXPECT_EQ(star.directed_path_count, 0u);
    EXPECT_TRUE(star.sample_path.empty());
    EXPECT_TRUE(star.sample_cycle.empty());
}

TEST(HamiltonianPathCycleTest, DegreeTwoNonHamiltonianAndDisconnectedGraphs) {
    // Two triangles joined by bridge (2,3): every vertex has degree >= 2 and 8 paths exist,
    // yet no Hamiltonian cycle exists because (2,3) is a cut-edge.
    const std::vector<std::pair<std::size_t, std::size_t>> bridged_triangles{
        {0, 1}, {1, 2}, {2, 0}, {3, 4}, {4, 5}, {5, 3}, {2, 3}};
    const auto bridged = analyze_hamiltonian(6, bridged_triangles);
    EXPECT_EQ(bridged.directed_path_count, 8u);
    EXPECT_TRUE(bridged.has_path);
    EXPECT_FALSE(bridged.has_cycle);
    expect_valid_walk(6, bridged_triangles, bridged.sample_path, false);
    EXPECT_TRUE(bridged.sample_cycle.empty());

    // Petersen graph (n = 10, 3-regular, bridgeless): has Hamiltonian paths, no Hamiltonian cycle.
    const std::vector<std::pair<std::size_t, std::size_t>> petersen{
        {0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 0},
        {5, 7}, {7, 9}, {9, 6}, {6, 8}, {8, 5},
        {0, 5}, {1, 6}, {2, 7}, {3, 8}, {4, 9}};
    const auto pet = analyze_hamiltonian(10, petersen);
    EXPECT_TRUE(pet.has_path);
    EXPECT_FALSE(pet.has_cycle);
    expect_valid_walk(10, petersen, pet.sample_path, false);
    EXPECT_TRUE(pet.sample_cycle.empty());

    // Disconnected union of two triangles: all degrees are 2, yet no path or cycle spans all vertices.
    const auto disjoint_k3 = analyze_hamiltonian(6, {{0, 1}, {1, 2}, {2, 0}, {3, 4}, {4, 5}, {5, 3}});
    EXPECT_FALSE(disjoint_k3.has_path);
    EXPECT_FALSE(disjoint_k3.has_cycle);
    EXPECT_EQ(disjoint_k3.directed_path_count, 0u);

    // Isolated vertices (n = 3, no edges).
    const auto edgeless = analyze_hamiltonian(3, {});
    EXPECT_FALSE(edgeless.has_path);
    EXPECT_FALSE(edgeless.has_cycle);
    EXPECT_EQ(edgeless.directed_path_count, 0u);
}

TEST(HamiltonianPathCycleTest, EdgeBoundsAndOverflowProtection) {
    const auto empty = analyze_hamiltonian(0, {});
    EXPECT_EQ(empty.directed_path_count, 0u);
    EXPECT_FALSE(empty.has_path);
    EXPECT_FALSE(empty.has_cycle);
    EXPECT_TRUE(empty.sample_path.empty());
    EXPECT_TRUE(empty.sample_cycle.empty());
    EXPECT_THROW(static_cast<void>(analyze_hamiltonian(0, {{0, 0}})), std::out_of_range);

    const auto single = analyze_hamiltonian(1, {});
    EXPECT_EQ(single.directed_path_count, 1u);
    EXPECT_TRUE(single.has_path);
    EXPECT_FALSE(single.has_cycle);
    EXPECT_EQ(single.sample_path, (std::vector<std::size_t>{0}));
    EXPECT_TRUE(single.sample_cycle.empty());

    const auto single_loop = analyze_hamiltonian(1, {{0, 0}});
    EXPECT_EQ(single_loop.directed_path_count, 1u);
    EXPECT_TRUE(single_loop.has_path);
    EXPECT_FALSE(single_loop.has_cycle);
    EXPECT_EQ(single_loop.sample_path, (std::vector<std::size_t>{0}));
    EXPECT_THROW(static_cast<void>(analyze_hamiltonian(1, {{0, 1}})), std::out_of_range);

    EXPECT_THROW(static_cast<void>(analyze_hamiltonian(21, {})), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(analyze_hamiltonian(3, {{0, 3}})), std::out_of_range);
    EXPECT_THROW(static_cast<void>(analyze_hamiltonian(3, {{3, 0}})), std::out_of_range);
}

} // namespace
} // namespace algo::graph

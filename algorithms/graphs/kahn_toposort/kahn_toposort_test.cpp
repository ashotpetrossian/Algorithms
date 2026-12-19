#include "kahn_toposort.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {
namespace {

void ExpectValidTopologicalOrder(
    std::size_t num_vertices,
    const std::vector<std::pair<std::size_t, std::size_t>>& edges) {
    const auto order = kahn_toposort(num_vertices, edges);
    ASSERT_TRUE(order.has_value());
    ASSERT_EQ(order->size(), num_vertices);

    std::vector<bool> seen(num_vertices, false);
    std::vector<std::size_t> pos(num_vertices, 0);
    for (std::size_t i = 0; i < num_vertices; ++i) {
        const std::size_t v = (*order)[i];
        ASSERT_LT(v, num_vertices);
        EXPECT_FALSE(seen[v]);
        seen[v] = true;
        pos[v] = i;
    }

    for (const auto& [u, v] : edges) {
        EXPECT_LT(pos[u], pos[v]);
    }
}

TEST(KahnToposortTest, ProducesValidTopologicalOrderForDags) {
    ExpectValidTopologicalOrder(
        6, {{5, 2}, {5, 0}, {4, 0}, {4, 1}, {2, 3}, {3, 1}});

    const auto animated = kahn_toposort(
        5, {{0, 2}, {0, 3}, {1, 2}, {2, 4}, {3, 4}});
    ASSERT_TRUE(animated.has_value());
    EXPECT_EQ(*animated, (std::vector<std::size_t>{0, 1, 3, 2, 4}));
}

TEST(KahnToposortTest, HandlesEdgeCasesAndDisconnectedGraphs) {
    const auto empty = kahn_toposort(0, {});
    ASSERT_TRUE(empty.has_value());
    EXPECT_TRUE(empty->empty());

    const auto single = kahn_toposort(1, {});
    ASSERT_TRUE(single.has_value());
    EXPECT_EQ(*single, (std::vector<std::size_t>{0}));

    const auto edgeless = kahn_toposort(4, {});
    ASSERT_TRUE(edgeless.has_value());
    EXPECT_EQ(*edgeless, (std::vector<std::size_t>{0, 1, 2, 3}));

    // Disconnected DAG components + isolated vertex 4
    ExpectValidTopologicalOrder(6, {{1, 0}, {3, 2}, {2, 5}});

    // Parallel / duplicate edges still decrement in-degrees accurately
    const auto parallel = kahn_toposort(3, {{0, 1}, {0, 1}, {1, 2}, {0, 2}});
    ASSERT_TRUE(parallel.has_value());
    EXPECT_EQ(*parallel, (std::vector<std::size_t>{0, 1, 2}));
}

TEST(KahnToposortTest, HandlesDeepLinearChain) {
    constexpr std::size_t kChainSize = 5000;
    std::vector<std::pair<std::size_t, std::size_t>> edges;
    edges.reserve(kChainSize - 1);
    for (std::size_t i = 0; i + 1 < kChainSize; ++i) {
        edges.emplace_back(i, i + 1);
    }
    ExpectValidTopologicalOrder(kChainSize, edges);
}

TEST(KahnToposortTest, DetectsCyclesIncludingPartialDags) {
    EXPECT_FALSE(kahn_toposort(1, {{0, 0}}).has_value());
    EXPECT_FALSE(kahn_toposort(2, {{0, 1}, {1, 0}}).has_value());
    EXPECT_FALSE(kahn_toposort(3, {{0, 1}, {1, 2}, {2, 0}}).has_value());
    EXPECT_FALSE(kahn_toposort(3, {{0, 1}, {1, 1}}).has_value());
    // DAG prefix feeding into a cycle (0 is processed before stalling at 1)
    EXPECT_FALSE(kahn_toposort(4, {{0, 1}, {1, 2}, {2, 3}, {3, 1}}).has_value());
    // Disconnected DAG component + cyclic component
    EXPECT_FALSE(kahn_toposort(4, {{0, 1}, {2, 3}, {3, 2}}).has_value());
}

TEST(KahnToposortTest, ThrowsOnOutOfRangeVertices) {
    EXPECT_THROW((void)kahn_toposort(3, {{0, 4}}), std::out_of_range);
    EXPECT_THROW((void)kahn_toposort(3, {{3, 0}}), std::out_of_range);
    EXPECT_THROW((void)kahn_toposort(0, {{0, 0}}), std::out_of_range);
}

} // namespace
} // namespace algo::graph

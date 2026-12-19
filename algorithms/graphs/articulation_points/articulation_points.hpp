#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {

// Iterative Tarjan DFS finding all articulation points (cut vertices) in an undirected graph.
// Runs in O(V + E) time, avoids recursion stack overflow, and emits sorted unique vertex IDs.
[[nodiscard]] inline std::vector<std::size_t> find_articulation_points(
    std::size_t num_vertices,
    const std::vector<std::pair<std::size_t, std::size_t>>& edges) {

    std::vector<std::vector<std::size_t>> adj(num_vertices);
    for (const auto& [u, v] : edges) {
        if (u >= num_vertices || v >= num_vertices) {
            throw std::out_of_range("find_articulation_points: vertex index out of range");
        }
        if (u == v) continue; // Self-loops cannot affect vertex connectivity.
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    constexpr std::size_t kUnvisited = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> disc(num_vertices, kUnvisited);
    std::vector<std::size_t> low(num_vertices, std::size_t{0});
    std::vector<std::size_t> parent(num_vertices, kUnvisited);
    std::vector<std::size_t> child_count(num_vertices, std::size_t{0});
    std::vector<std::uint8_t> is_art(num_vertices, std::uint8_t{0});
    std::size_t timer = 0;

    struct Frame {
        std::size_t u = 0;
        std::size_t next_idx = 0;
    };
    std::vector<Frame> stack;

    for (std::size_t start = 0; start < num_vertices; ++start) {
        if (disc[start] != kUnvisited) continue;

        disc[start] = low[start] = timer++;
        stack.push_back(Frame{start, std::size_t{0}});

        while (!stack.empty()) {
            auto& f = stack.back();
            const std::size_t u = f.u;

            if (f.next_idx < adj[u].size()) {
                const std::size_t v = adj[u][f.next_idx++];
                if (disc[v] == kUnvisited) {
                    parent[v] = u;
                    ++child_count[u];
                    disc[v] = low[v] = timer++;
                    stack.push_back(Frame{v, std::size_t{0}});
                } else if (v != parent[u]) {
                    // Use disc[v] (not low[v]) so a back-edge to a cut vertex does not bypass it.
                    low[u] = std::min(low[u], disc[v]);
                }
            } else {
                stack.pop_back();
                const std::size_t p = parent[u];
                if (p != kUnvisited) {
                    low[p] = std::min(low[p], low[u]);
                    if (parent[p] != kUnvisited && low[u] >= disc[p]) {
                        is_art[p] = 1;
                    }
                } else if (child_count[u] > 1) {
                    // DFS root is a cut vertex iff it has at least two independent tree children.
                    is_art[u] = 1;
                }
            }
        }
    }

    std::vector<std::size_t> result;
    for (std::size_t u = 0; u < num_vertices; ++u) {
        if (is_art[u] != 0) {
            result.push_back(u);
        }
    }
    return result;
}

} // namespace algo::graph

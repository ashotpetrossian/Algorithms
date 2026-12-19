#pragma once

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {

// Iterative Tarjan DFS finding all bridges (cut edges) in an undirected multigraph in O(V + E).
// Tracks parent edge IDs (not just parent vertex) so parallel edges are never falsely marked as bridges.
[[nodiscard]] inline std::vector<std::pair<std::size_t, std::size_t>> find_bridges(
    std::size_t num_vertices,
    const std::vector<std::pair<std::size_t, std::size_t>>& edges) {

    struct AdjEdge {
        std::size_t to;
        std::size_t id;
    };

    std::vector<std::vector<AdjEdge>> adj(num_vertices);
    for (std::size_t id = 0; id < edges.size(); ++id) {
        const auto [u, v] = edges[id];
        if (u >= num_vertices || v >= num_vertices) {
            throw std::out_of_range("find_bridges: vertex index out of range");
        }
        if (u == v) continue; // self-loops are never bridges
        adj[u].push_back(AdjEdge{v, id});
        adj[v].push_back(AdjEdge{u, id});
    }

    constexpr std::size_t kUnvisited = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> disc(num_vertices, kUnvisited);
    std::vector<std::size_t> low(num_vertices, 0);
    std::vector<std::size_t> parent(num_vertices, kUnvisited);
    std::vector<std::size_t> parent_edge(num_vertices, kUnvisited);
    std::vector<std::pair<std::size_t, std::size_t>> bridges;
    std::size_t timer = 0;

    struct Frame {
        std::size_t u = 0;
        std::size_t next_idx = 0;
    };
    std::vector<Frame> stack;

    for (std::size_t start = 0; start < num_vertices; ++start) {
        if (disc[start] != kUnvisited) continue;

        disc[start] = low[start] = timer++;
        stack.push_back(Frame{start, 0});

        while (!stack.empty()) {
            const std::size_t u = stack.back().u;
            const std::size_t idx = stack.back().next_idx;

            if (idx < adj[u].size()) {
                stack.back().next_idx = idx + 1;
                const AdjEdge e = adj[u][idx];
                if (e.id == parent_edge[u]) {
                    continue; // ignore ONLY the exact tree edge used to enter u
                }
                if (disc[e.to] == kUnvisited) {
                    parent[e.to] = u;
                    parent_edge[e.to] = e.id;
                    disc[e.to] = low[e.to] = timer++;
                    stack.push_back(Frame{e.to, 0});
                } else {
                    low[u] = std::min(low[u], disc[e.to]);
                }
            } else {
                stack.pop_back();
                const std::size_t p = parent[u];
                if (p != kUnvisited) {
                    low[p] = std::min(low[p], low[u]);
                    if (low[u] > disc[p]) {
                        bridges.emplace_back(std::min(p, u), std::max(p, u));
                    }
                }
            }
        }
    }

    std::sort(bridges.begin(), bridges.end());
    return bridges;
}

} // namespace algo::graph

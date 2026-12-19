#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {

// Kahn's BFS topological sort in O(V + E) time and space.
// Returns a valid topological ordering if the directed graph is a DAG,
// or std::nullopt if at least one directed cycle exists.
[[nodiscard]] inline std::optional<std::vector<std::size_t>> kahn_toposort(
    std::size_t num_vertices,
    const std::vector<std::pair<std::size_t, std::size_t>>& directed_edges) {

    std::vector<std::vector<std::size_t>> adj(num_vertices);
    std::vector<std::size_t> indegree(num_vertices, 0);

    for (const auto& [u, v] : directed_edges) {
        if (u >= num_vertices || v >= num_vertices) {
            throw std::out_of_range("kahn_toposort: vertex index out of range");
        }
        adj[u].push_back(v);
        ++indegree[v];
    }

    // Reuse `order` as a contiguous FIFO queue; `order` never reallocates past `num_vertices`.
    std::vector<std::size_t> order;
    order.reserve(num_vertices);
    for (std::size_t u = 0; u < num_vertices; ++u) {
        if (indegree[u] == 0) {
            order.push_back(u);
        }
    }

    for (std::size_t head = 0; head < order.size(); ++head) {
        const std::size_t u = order[head];
        for (const std::size_t v : adj[u]) {
            if (--indegree[v] == 0) {
                order.push_back(v);
            }
        }
    }

    if (order.size() != num_vertices) {
        return std::nullopt;
    }
    return order;
}

} // namespace algo::graph

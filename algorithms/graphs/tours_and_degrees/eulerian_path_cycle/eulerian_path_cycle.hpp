#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {

struct EulerianResult {
    bool is_cycle = false;
    std::vector<std::size_t> vertices; // length == E + 1 for non-empty edge sets

    bool operator==(const EulerianResult&) const = default;
};

// Iterative Hierholzer's algorithm for directed Eulerian path or cycle in O(V + E).
// Returns std::nullopt if no Eulerian trail exists. Safe on empty graphs and deep edge chains.
[[nodiscard]] inline std::optional<EulerianResult> find_directed_eulerian_path(
    std::size_t num_vertices,
    const std::vector<std::pair<std::size_t, std::size_t>>& directed_edges) {

    if (directed_edges.empty()) {
        if (num_vertices == 0) {
            return EulerianResult{true, {}};
        }
        return EulerianResult{true, {std::size_t{0}}};
    }

    std::vector<std::size_t> in_deg(num_vertices, 0);
    std::vector<std::size_t> out_deg(num_vertices, 0);

    for (const auto& [u, v] : directed_edges) {
        if (u >= num_vertices || v >= num_vertices) {
            throw std::out_of_range("find_directed_eulerian_path: vertex index out of range");
        }
        ++out_deg[u];
        ++in_deg[v];
    }

    std::size_t start_candidates = 0;
    std::size_t end_candidates = 0;
    std::size_t start_node = num_vertices;

    for (std::size_t u = 0; u < num_vertices; ++u) {
        if (out_deg[u] == in_deg[u] + 1) {
            ++start_candidates;
            start_node = u;
        } else if (in_deg[u] == out_deg[u] + 1) {
            ++end_candidates;
        } else if (in_deg[u] != out_deg[u]) {
            return std::nullopt;
        }
    }

    if (!((start_candidates == 0 && end_candidates == 0) ||
          (start_candidates == 1 && end_candidates == 1))) {
        return std::nullopt;
    }

    const bool is_cycle = (start_candidates == 0);
    if (start_node == num_vertices) {
        for (std::size_t u = 0; u < num_vertices; ++u) {
            if (out_deg[u] > 0) {
                start_node = u;
                break;
            }
        }
    }

    // Compressed sparse row (CSR) adjacency avoids V separate heap allocations.
    std::vector<std::size_t> head(num_vertices + 1, 0);
    for (std::size_t u = 0; u < num_vertices; ++u) {
        head[u + 1] = head[u] + out_deg[u];
    }
    std::vector<std::size_t> cursor = head;
    std::vector<std::size_t> flat_adj(directed_edges.size());
    for (const auto& [u, v] : directed_edges) {
        flat_adj[cursor[u]++] = v;
    }

    // Iterative Hierholzer using an explicit stack (zero recursion stack overflow).
    std::vector<std::size_t> st;
    std::vector<std::size_t> trail;
    st.reserve(directed_edges.size() + 1);
    trail.reserve(directed_edges.size() + 1);
    st.push_back(start_node);

    while (!st.empty()) {
        const std::size_t u = st.back();
        if (cursor[u] > head[u]) {
            st.push_back(flat_adj[--cursor[u]]);
        } else {
            trail.push_back(u);
            st.pop_back();
        }
    }

    // All edges must be traversed (otherwise edges reside in disconnected components).
    if (trail.size() != directed_edges.size() + 1) {
        return std::nullopt;
    }

    std::reverse(trail.begin(), trail.end());
    return EulerianResult{is_cycle, std::move(trail)};
}

} // namespace algo::graph

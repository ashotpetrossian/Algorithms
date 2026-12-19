#pragma once

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {

// Iterative Tarjan's Strongly Connected Components (SCC) algorithm in strict O(V + E).
// Uses low[u] = min(low[u], disc[v]) on active stack edges so the low-link invariant holds strictly.
// Returns SCCs in reverse topological order of the condensation DAG (each SCC sorted ascending).
[[nodiscard]] inline std::vector<std::vector<std::size_t>> tarjan_scc(
    std::size_t num_vertices,
    const std::vector<std::pair<std::size_t, std::size_t>>& directed_edges) {

    std::vector<std::vector<std::size_t>> adj(num_vertices);
    for (const auto& [u, v] : directed_edges) {
        if (u >= num_vertices || v >= num_vertices) {
            throw std::out_of_range("tarjan_scc: vertex index out of range");
        }
        adj[u].push_back(v);
    }

    constexpr std::size_t kUnvisited = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> disc(num_vertices, kUnvisited);
    std::vector<std::size_t> low(num_vertices, 0);
    std::vector<unsigned char> on_stack(num_vertices, 0);
    std::vector<std::size_t> comp_id(num_vertices, 0);
    std::vector<std::size_t> comp_sizes;
    std::vector<std::size_t> tarjan_stack;
    tarjan_stack.reserve(num_vertices);
    std::size_t timer = 0;

    struct Frame {
        std::size_t u = 0;
        std::size_t next_idx = 0;
    };
    std::vector<Frame> call_stack;

    for (std::size_t start = 0; start < num_vertices; ++start) {
        if (disc[start] != kUnvisited) continue;

        disc[start] = low[start] = timer++;
        tarjan_stack.push_back(start);
        on_stack[start] = 1;
        call_stack.push_back(Frame{start, std::size_t{0}});

        while (!call_stack.empty()) {
            const std::size_t u = call_stack.back().u;
            const std::size_t idx = call_stack.back().next_idx;

            if (idx < adj[u].size()) {
                call_stack.back().next_idx = idx + 1;
                const std::size_t v = adj[u][idx];
                if (disc[v] == kUnvisited) {
                    disc[v] = low[v] = timer++;
                    tarjan_stack.push_back(v);
                    on_stack[v] = 1;
                    call_stack.push_back(Frame{v, std::size_t{0}});
                } else if (on_stack[v] != 0) {
                    low[u] = std::min(low[u], disc[v]);
                }
            } else {
                call_stack.pop_back();
                if (!call_stack.empty()) {
                    const std::size_t p = call_stack.back().u;
                    low[p] = std::min(low[p], low[u]);
                }
                if (low[u] == disc[u]) {
                    const std::size_t cid = comp_sizes.size();
                    std::size_t count = 0;
                    while (true) {
                        const std::size_t w = tarjan_stack.back();
                        tarjan_stack.pop_back();
                        on_stack[w] = 0;
                        comp_id[w] = cid;
                        ++count;
                        if (w == u) break;
                    }
                    comp_sizes.push_back(count);
                }
            }
        }
    }

    // Bucket vertices in ascending index order so every SCC is sorted in O(V) total time.
    std::vector<std::vector<std::size_t>> sccs(comp_sizes.size());
    for (std::size_t cid = 0; cid < comp_sizes.size(); ++cid) {
        sccs[cid].reserve(comp_sizes[cid]);
    }
    for (std::size_t v = 0; v < num_vertices; ++v) {
        sccs[comp_id[v]].push_back(v);
    }

    return sccs;
}

} // namespace algo::graph

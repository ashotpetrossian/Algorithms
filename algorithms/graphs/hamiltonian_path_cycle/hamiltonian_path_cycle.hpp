#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {

struct HamiltonianSummary {
    std::uint64_t directed_path_count = 0; // total ordered Hamiltonian paths across all start vertices
    bool has_path = false;
    bool has_cycle = false;                // simple undirected cycle (requires n >= 3)
    std::vector<std::size_t> sample_path;  // one valid Hamiltonian path if has_path
    std::vector<std::size_t> sample_cycle; // one valid Hamiltonian cycle (closed: front == back) if has_cycle
};

namespace detail {

[[nodiscard]] inline std::vector<std::size_t> reconstruct_hamiltonian_path(
    std::size_t n,
    std::size_t full_mask,
    std::size_t end_vertex,
    const std::vector<std::uint8_t>& parent_table,
    std::size_t mask_shift) {

    std::vector<std::size_t> path;
    path.reserve(n);
    std::size_t mask = full_mask;
    std::size_t cur = end_vertex;
    while (cur < n) {
        path.push_back(cur);
        const std::uint8_t prev = parent_table[(mask >> mask_shift) * n + cur];
        mask ^= (std::size_t{1} << cur);
        cur = (prev < n) ? static_cast<std::size_t>(prev) : n;
    }
    std::reverse(path.begin(), path.end());
    return path;
}

} // namespace detail

// Exact Bitmask DP solver for undirected simple graphs in O(n^2 * 2^n) time.
// Deduplicates parallel edges, ignores self-loops, uses 64-bit counts, flat 1D DP storage,
// and enforces n <= 20 (since 20! < 2^64 and 2^20 * 20 states fit comfortably in memory).
[[nodiscard]] inline HamiltonianSummary analyze_hamiltonian(
    std::size_t num_vertices,
    const std::vector<std::pair<std::size_t, std::size_t>>& undirected_edges) {

    if (num_vertices > 20) {
        throw std::invalid_argument("analyze_hamiltonian: bitmask DP supports num_vertices <= 20");
    }
    if (num_vertices == 0) {
        if (!undirected_edges.empty()) {
            throw std::out_of_range("analyze_hamiltonian: vertex index out of range");
        }
        return HamiltonianSummary{0, false, false, {}, {}};
    }
    if (num_vertices == 1) {
        for (const auto& [u, v] : undirected_edges) {
            if (u >= 1 || v >= 1) {
                throw std::out_of_range("analyze_hamiltonian: vertex index out of range");
            }
        }
        return HamiltonianSummary{1, true, false, {0}, {}};
    }

    const std::size_t n = num_vertices;
    std::vector<std::uint32_t> adj_mask(n, 0);
    for (const auto& [u, v] : undirected_edges) {
        if (u >= n || v >= n) {
            throw std::out_of_range("analyze_hamiltonian: vertex index out of range");
        }
        if (u == v) {
            continue;
        }
        adj_mask[u] |= (std::uint32_t{1} << v);
        adj_mask[v] |= (std::uint32_t{1} << u);
    }

    constexpr std::uint8_t kUnvisited = 255;
    constexpr std::uint8_t kRoot = 254;

    const std::size_t total_masks = std::size_t{1} << n;
    const std::size_t full_mask = total_masks - 1;

    // 1. Count all ordered Hamiltonian paths: dp[mask * n + u] = #paths visiting `mask` ending at `u`.
    std::vector<std::uint64_t> dp(total_masks * n, 0);
    std::vector<std::uint8_t> parent(total_masks * n, kUnvisited);

    for (std::size_t u = 0; u < n; ++u) {
        dp[(std::size_t{1} << u) * n + u] = 1;
    }

    for (std::size_t mask = 1; mask < full_mask; ++mask) {
        const std::size_t row_off = mask * n;
        const auto unvisited_mask = ~static_cast<std::uint32_t>(mask);
        for (std::size_t u = 0; u < n; ++u) {
            const std::uint64_t ways = dp[row_off + u];
            if (ways == 0) {
                continue;
            }
            std::uint32_t nexts = adj_mask[u] & unvisited_mask;
            while (nexts != 0) {
                const auto v = static_cast<std::size_t>(std::countr_zero(nexts));
                nexts &= (nexts - 1);
                const std::size_t nidx = (mask | (std::size_t{1} << v)) * n + v;
                if (dp[nidx] == 0) {
                    parent[nidx] = static_cast<std::uint8_t>(u);
                }
                dp[nidx] += ways;
            }
        }
    }

    HamiltonianSummary result;
    std::size_t path_end = n;
    const std::size_t full_off = full_mask * n;
    for (std::size_t u = 0; u < n; ++u) {
        result.directed_path_count += dp[full_off + u];
        if (dp[full_off + u] > 0 && path_end == n) {
            path_end = u;
        }
    }

    if (path_end < n) {
        result.has_path = true;
        result.sample_path = detail::reconstruct_hamiltonian_path(n, full_mask, path_end, parent, 0);
    }

    // 2. Simple undirected Hamiltonian cycle exists iff n >= 3, every vertex has degree >= 2,
    //    and a path from anchor 0 visits all nodes and closes back to 0.
    const bool min_degree_two =
        n >= 3 && std::all_of(adj_mask.begin(), adj_mask.end(), [](std::uint32_t m) {
            return std::popcount(m) >= 2;
        });

    if (min_degree_two && result.has_path) {
        const std::size_t half_masks = total_masks >> 1; // only odd masks (bit 0 set)
        std::vector<std::uint8_t> cyc_par(half_masks * n, kUnvisited);
        cyc_par[0 * n + 0] = kRoot;

        for (std::size_t mask = 1; mask < full_mask; mask += 2) {
            const std::size_t row_off = (mask >> 1) * n;
            const auto unvisited_mask = ~static_cast<std::uint32_t>(mask);
            for (std::size_t u = 0; u < n; ++u) {
                if (cyc_par[row_off + u] == kUnvisited) {
                    continue;
                }
                std::uint32_t nexts = adj_mask[u] & unvisited_mask;
                while (nexts != 0) {
                    const auto v = static_cast<std::size_t>(std::countr_zero(nexts));
                    nexts &= (nexts - 1);
                    const std::size_t nidx = ((mask | (std::size_t{1} << v)) >> 1) * n + v;
                    if (cyc_par[nidx] == kUnvisited) {
                        cyc_par[nidx] = static_cast<std::uint8_t>(u);
                    }
                }
            }
        }

        const std::size_t cyc_full_off = (full_mask >> 1) * n;
        for (std::size_t u = 1; u < n; ++u) {
            if (cyc_par[cyc_full_off + u] != kUnvisited && ((adj_mask[u] & 1U) != 0U)) {
                result.has_cycle = true;
                result.sample_cycle = detail::reconstruct_hamiltonian_path(n, full_mask, u, cyc_par, 1);
                result.sample_cycle.push_back(0);
                break;
            }
        }
    }

    return result;
}

} // namespace algo::graph

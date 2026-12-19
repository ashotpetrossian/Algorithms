#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {

struct TspEdge {
    std::size_t u = 0;
    std::size_t v = 0;
    std::int64_t weight = 0;
};

struct TspResult {
    std::int64_t min_cost = 0;
    std::vector<std::size_t> tour; // closed tour starting and ending at `start`
};

namespace detail {

[[nodiscard]] inline std::int64_t checked_add_i64(std::int64_t a, std::int64_t b) {
    constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
    constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();
    if ((b > 0 && a > kMax - b) || (b < 0 && a < kMin - b)) {
        throw std::overflow_error("solve_tsp: tour cost overflows int64_t");
    }
    return a + b;
}

} // namespace detail

// Exact Held-Karp Bitmask DP Traveling Salesman solver in O(n^2 * 2^(n-1)) time.
// Iterates only subsets containing `start`, supports directed & undirected graphs (including
// negative and large 64-bit weights via explicit presence flags and checked addition),
// keeps minimum weight on parallel edges, handles n == 1 -> cost 0, and reconstructs the optimal tour.
[[nodiscard]] inline std::optional<TspResult> solve_tsp(
    std::size_t num_vertices,
    const std::vector<TspEdge>& edges,
    std::size_t start = 0,
    bool undirected = true) {

    if (num_vertices == 0) {
        if (!edges.empty()) {
            throw std::out_of_range("solve_tsp: edge vertex out of range");
        }
        return std::nullopt;
    }
    if (num_vertices > 20) {
        throw std::invalid_argument("solve_tsp: Held-Karp DP supports num_vertices <= 20");
    }
    if (start >= num_vertices) {
        throw std::out_of_range("solve_tsp: start vertex out of range");
    }

    const std::size_t n = num_vertices;
    std::vector<std::int64_t> cost(n * n, 0);
    std::vector<std::uint8_t> has_edge(n * n, 0);

    for (const auto& e : edges) {
        if (e.u >= n || e.v >= n) {
            throw std::out_of_range("solve_tsp: edge vertex out of range");
        }
        if (e.u == e.v) continue;
        const std::size_t uv = e.u * n + e.v;
        if (!has_edge[uv] || e.weight < cost[uv]) {
            has_edge[uv] = 1;
            cost[uv] = e.weight;
        }
        if (undirected) {
            const std::size_t vu = e.v * n + e.u;
            if (!has_edge[vu] || e.weight < cost[vu]) {
                has_edge[vu] = 1;
                cost[vu] = e.weight;
            }
        }
    }

    if (n == 1) {
        return TspResult{0, {start, start}};
    }

    const std::size_t total_masks = std::size_t{1} << n;
    const std::size_t full_mask = total_masks - 1;
    const std::size_t start_bit = std::size_t{1} << start;

    // Flat 1D DP tables for cache locality and minimal allocator overhead.
    std::vector<std::int64_t> dp(total_masks * n, 0);
    std::vector<std::uint8_t> dp_valid(total_masks * n, 0);
    std::vector<std::uint8_t> parent(total_masks * n, 255);

    dp[start_bit * n + start] = 0;
    dp_valid[start_bit * n + start] = 1;

    for (std::size_t mask = start_bit; mask < total_masks; ++mask) {
        if ((mask & start_bit) == 0) continue; // Only subsets containing `start` are reachable.
        const std::size_t row_off = mask * n;
        for (std::size_t u = 0; u < n; ++u) {
            if (!dp_valid[row_off + u]) continue;
            const std::int64_t cur = dp[row_off + u];

            for (std::size_t v = 0; v < n; ++v) {
                if ((mask & (std::size_t{1} << v)) != 0 || !has_edge[u * n + v]) continue;
                const std::size_t nmask = mask | (std::size_t{1} << v);
                const std::size_t next_idx = nmask * n + v;
                const std::int64_t cand = detail::checked_add_i64(cur, cost[u * n + v]);
                if (!dp_valid[next_idx] || cand < dp[next_idx]) {
                    dp_valid[next_idx] = 1;
                    dp[next_idx] = cand;
                    parent[next_idx] = static_cast<std::uint8_t>(u);
                }
            }
        }
    }

    bool found = false;
    std::int64_t best_cost = 0;
    std::size_t best_last = n;
    const std::size_t full_off = full_mask * n;
    for (std::size_t u = 0; u < n; ++u) {
        if (u == start || !dp_valid[full_off + u] || !has_edge[u * n + start]) continue;
        const std::int64_t total = detail::checked_add_i64(dp[full_off + u], cost[u * n + start]);
        if (!found || total < best_cost) {
            found = true;
            best_cost = total;
            best_last = u;
        }
    }

    if (!found) {
        return std::nullopt;
    }

    std::vector<std::size_t> tour;
    tour.reserve(n + 1);
    std::size_t mask = full_mask;
    std::size_t cur = best_last;
    while (cur < n) {
        tour.push_back(cur);
        const std::uint8_t prev = parent[mask * n + cur];
        mask ^= (std::size_t{1} << cur);
        cur = (prev == 255) ? n : static_cast<std::size_t>(prev);
    }
    std::reverse(tour.begin(), tour.end());
    tour.push_back(start);

    return TspResult{best_cost, std::move(tour)};
}

} // namespace algo::graph

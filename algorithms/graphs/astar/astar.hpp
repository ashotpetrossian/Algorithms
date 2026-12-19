#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <queue>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace algo::graph {

struct AStarEdge {
    std::size_t u = 0;
    std::size_t v = 0;
    std::int64_t weight = 0;
};

struct AStarResult {
    std::int64_t cost = 0;
    std::vector<std::size_t> path;
    std::size_t expanded_nodes = 0;
};

struct GridPos {
    std::size_t row = 0;
    std::size_t col = 0;

    [[nodiscard]] constexpr bool operator==(const GridPos&) const = default;
};

struct AStarGridResult {
    std::int64_t cost = 0;
    std::vector<GridPos> path;
    std::size_t expanded_nodes = 0;
};

// General weighted-graph A* search.
// Optimal for any admissible heuristic h(u) <= dist*(u, target) with h(u) >= 0 and non-negative
// edge weights (supports re-opening so even inconsistent admissible heuristics stay optimal).
template <typename Heuristic>
[[nodiscard]] inline std::optional<AStarResult> astar_search(
    std::size_t num_vertices,
    const std::vector<AStarEdge>& edges,
    std::size_t source,
    std::size_t target,
    Heuristic&& heuristic,
    bool directed = true) {

    if (source >= num_vertices || target >= num_vertices) {
        throw std::out_of_range("astar_search: source or target vertex out of range");
    }

    std::vector<std::vector<std::pair<std::size_t, std::int64_t>>> adj(num_vertices);
    for (const auto& e : edges) {
        if (e.u >= num_vertices || e.v >= num_vertices) {
            throw std::out_of_range("astar_search: edge vertex out of range");
        }
        if (e.weight < 0) {
            throw std::invalid_argument("astar_search: negative edge weights are not allowed");
        }
        adj[e.u].emplace_back(e.v, e.weight);
        if (!directed && e.u != e.v) {
            adj[e.v].emplace_back(e.u, e.weight);
        }
    }

    constexpr std::int64_t kInf = std::numeric_limits<std::int64_t>::max();
    constexpr std::size_t kNoParent = std::numeric_limits<std::size_t>::max();

    auto eval_h = [&](std::size_t v) -> std::int64_t {
        const auto raw_h = heuristic(v);
        using H = std::remove_cvref_t<decltype(raw_h)>;
        if constexpr (std::is_unsigned_v<H>) {
            if constexpr (sizeof(H) >= sizeof(std::int64_t)) {
                if (raw_h > static_cast<H>(kInf)) {
                    throw std::overflow_error("astar_search: heuristic value overflows int64_t");
                }
            }
            return static_cast<std::int64_t>(raw_h);
        } else {
            if (raw_h < 0) {
                throw std::invalid_argument("astar_search: heuristic value must be non-negative");
            }
            return static_cast<std::int64_t>(raw_h);
        }
    };

    std::vector<std::int64_t> g_score(num_vertices, kInf);
    std::vector<std::size_t> parent(num_vertices, kNoParent);
    g_score[source] = 0;

    // Min-heap ordered by (f = g + h, h, g, vertex): smaller h (larger g) breaks f-ties toward goal.
    using HeapEntry = std::tuple<std::int64_t, std::int64_t, std::int64_t, std::size_t>;
    std::priority_queue<HeapEntry, std::vector<HeapEntry>, std::greater<HeapEntry>> open;

    const std::int64_t h_src = eval_h(source);
    open.emplace(h_src, h_src, 0, source);

    std::size_t expanded = 0;
    while (!open.empty()) {
        const auto [f, h, g, u] = open.top();
        open.pop();
        (void)f;
        (void)h;

        if (g > g_score[u]) {
            continue;
        }
        ++expanded;

        if (u == target) {
            std::vector<std::size_t> path;
            for (std::size_t cur = target; cur != kNoParent; cur = parent[cur]) {
                path.push_back(cur);
                if (cur == source) {
                    break;
                }
            }
            std::reverse(path.begin(), path.end());
            return AStarResult{g_score[target], std::move(path), expanded};
        }

        for (const auto& [v, w] : adj[u]) {
            if (w >= kInf - g) {
                throw std::overflow_error("astar_search: g-score overflows int64_t");
            }
            const std::int64_t new_g = g + w;
            if (new_g < g_score[v]) {
                const std::int64_t hv = eval_h(v);
                if (hv > kInf - new_g) {
                    throw std::overflow_error("astar_search: f-score overflow");
                }
                g_score[v] = new_g;
                parent[v] = u;
                open.emplace(new_g + hv, hv, new_g, v);
            }
        }
    }

    return std::nullopt;
}

// 4-directional 2D grid A* search using the exact admissible & consistent Manhattan heuristic.
// Cell value 0 is walkable; any non-zero cell is an obstacle.
[[nodiscard]] inline std::optional<AStarGridResult> astar_grid(
    const std::vector<std::vector<int>>& grid,
    GridPos start,
    GridPos goal) {

    if (grid.empty() || grid[0].empty()) {
        throw std::invalid_argument("astar_grid: grid must be non-empty");
    }
    const std::size_t rows = grid.size();
    const std::size_t cols = grid[0].size();
    for (const auto& row : grid) {
        if (row.size() != cols) {
            throw std::invalid_argument("astar_grid: jagged grid rows are not allowed");
        }
    }
    if (start.row >= rows || start.col >= cols || goal.row >= rows || goal.col >= cols) {
        throw std::out_of_range("astar_grid: start or goal position out of range");
    }
    if (grid[start.row][start.col] != 0 || grid[goal.row][goal.col] != 0) {
        return std::nullopt;
    }

    auto manhattan = [&](GridPos p) -> std::int64_t {
        const auto dr = (p.row > goal.row) ? (p.row - goal.row) : (goal.row - p.row);
        const auto dc = (p.col > goal.col) ? (p.col - goal.col) : (goal.col - p.col);
        return static_cast<std::int64_t>(dr + dc);
    };
    auto id = [&](std::size_t r, std::size_t c) -> std::size_t { return r * cols + c; };

    const std::size_t total = rows * cols;
    constexpr std::int64_t kInf = std::numeric_limits<std::int64_t>::max();
    constexpr std::size_t kNoParent = std::numeric_limits<std::size_t>::max();

    std::vector<std::int64_t> g_score(total, kInf);
    std::vector<std::size_t> parent(total, kNoParent);

    const std::size_t start_id = id(start.row, start.col);
    const std::size_t goal_id = id(goal.row, goal.col);
    g_score[start_id] = 0;

    using HeapEntry = std::tuple<std::int64_t, std::int64_t, std::int64_t, std::size_t>;
    std::priority_queue<HeapEntry, std::vector<HeapEntry>, std::greater<HeapEntry>> open;
    const std::int64_t h0 = manhattan(start);
    open.emplace(h0, h0, 0, start_id);

    constexpr std::array<std::pair<int, int>, 4> kDirs = {{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};
    std::size_t expanded = 0;

    while (!open.empty()) {
        const auto [f, h, g, u] = open.top();
        open.pop();
        (void)f;
        (void)h;

        if (g > g_score[u]) {
            continue;
        }
        ++expanded;

        if (u == goal_id) {
            std::vector<GridPos> path;
            for (std::size_t cur = goal_id; cur != kNoParent; cur = parent[cur]) {
                path.push_back(GridPos{cur / cols, cur % cols});
                if (cur == start_id) {
                    break;
                }
            }
            std::reverse(path.begin(), path.end());
            return AStarGridResult{g_score[goal_id], std::move(path), expanded};
        }

        const std::size_t r = u / cols;
        const std::size_t c = u % cols;
        for (const auto& [dr, dc] : kDirs) {
            const auto nr = static_cast<std::ptrdiff_t>(r) + dr;
            const auto nc = static_cast<std::ptrdiff_t>(c) + dc;
            if (nr < 0 || nc < 0) continue;
            const auto ur = static_cast<std::size_t>(nr);
            const auto uc = static_cast<std::size_t>(nc);
            if (ur >= rows || uc >= cols || grid[ur][uc] != 0) continue;

            const std::size_t v = id(ur, uc);
            const std::int64_t new_g = g + 1;
            if (new_g < g_score[v]) {
                g_score[v] = new_g;
                parent[v] = u;
                const std::int64_t hv = manhattan(GridPos{ur, uc});
                open.emplace(new_g + hv, hv, new_g, v);
            }
        }
    }

    return std::nullopt;
}

} // namespace algo::graph

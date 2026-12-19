#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

namespace algo::graph {

struct DinicEdge {
    std::size_t to = 0;
    std::size_t rev = 0;
    std::int64_t cap = 0;
    std::int64_t flow = 0;

    [[nodiscard]] constexpr std::int64_t remaining() const noexcept { return cap - flow; }
};

// Dinic's Maximum Flow: BFS level graph + Even-Itai current-arc blocking-flow DFS.
// Worst-case time: O(V^2 * E) on general networks; O(E * sqrt(V)) on unit/bipartite networks.
// Space complexity: O(V + E).
class Dinic {
public:
    explicit Dinic(std::size_t num_vertices)
        : n_(num_vertices), adj_(num_vertices), level_(num_vertices, -1), ptr_(num_vertices, 0) {}

    void add_edge(std::size_t from, std::size_t to, std::int64_t capacity) {
        check_vertex(from);
        check_vertex(to);
        if (capacity < 0) {
            throw std::invalid_argument("Dinic::add_edge: capacity must be non-negative");
        }
        if (from == to || capacity == 0) {
            return;
        }
        const std::size_t fwd_idx = adj_[from].size();
        const std::size_t rev_idx = adj_[to].size();
        adj_[from].push_back(DinicEdge{to, rev_idx, capacity, 0});
        adj_[to].push_back(DinicEdge{from, fwd_idx, 0, 0});
    }

    // Resets all flows to 0 and computes exact maximum s-t flow.
    [[nodiscard]] std::int64_t max_flow(std::size_t source, std::size_t sink) {
        check_vertex(source);
        check_vertex(sink);
        if (source == sink) {
            throw std::invalid_argument("Dinic::max_flow: source and sink must differ");
        }
        reset_flows();

        constexpr std::int64_t kInf = std::numeric_limits<std::int64_t>::max();
        std::int64_t total_flow = 0;

        while (bfs(source, sink)) {
            std::fill(ptr_.begin(), ptr_.end(), std::size_t{0});
            while (true) {
                const std::int64_t pushed = dfs(source, sink, kInf);
                if (pushed == 0) {
                    break;
                }
                if (pushed > kInf - total_flow) {
                    reset_flows();
                    throw std::overflow_error("Dinic::max_flow: total flow overflows int64_t");
                }
                total_flow += pushed;
            }
        }
        return total_flow;
    }

    // Returns the S-side reachability mask in the current residual graph (call after max_flow;
    // flows are reset to 0 if max_flow throws std::overflow_error).
    [[nodiscard]] std::vector<bool> min_cut_reachable(std::size_t source) const {
        check_vertex(source);
        std::vector<bool> reach(n_, false);
        std::queue<std::size_t> q;
        reach[source] = true;
        q.push(source);
        while (!q.empty()) {
            const std::size_t u = q.front();
            q.pop();
            for (const auto& e : adj_[u]) {
                if (!reach[e.to] && e.remaining() > 0) {
                    reach[e.to] = true;
                    q.push(e.to);
                }
            }
        }
        return reach;
    }

    [[nodiscard]] std::size_t num_vertices() const noexcept { return n_; }
    [[nodiscard]] const std::vector<std::vector<DinicEdge>>& graph() const noexcept { return adj_; }

private:
    void check_vertex(std::size_t v) const {
        if (v >= n_) {
            throw std::out_of_range("Dinic: vertex index out of range");
        }
    }

    void reset_flows() noexcept {
        for (auto& edges : adj_) {
            for (auto& e : edges) {
                e.flow = 0;
            }
        }
    }

    bool bfs(std::size_t source, std::size_t sink) {
        std::fill(level_.begin(), level_.end(), -1);
        std::queue<std::size_t> q;
        level_[source] = 0;
        q.push(source);
        while (!q.empty()) {
            const std::size_t u = q.front();
            q.pop();
            for (const auto& e : adj_[u]) {
                if (level_[e.to] == -1 && e.remaining() > 0) {
                    level_[e.to] = level_[u] + 1;
                    q.push(e.to);
                }
            }
        }
        return level_[sink] != -1;
    }

    std::int64_t dfs(std::size_t u, std::size_t sink, std::int64_t pushed) {
        if (u == sink || pushed == 0) {
            return pushed;
        }
        for (std::size_t& cid = ptr_[u]; cid < adj_[u].size(); ++cid) {
            auto& e = adj_[u][cid];
            const std::int64_t rem = e.remaining();
            if (rem > 0 && level_[e.to] == level_[u] + 1) {
                const std::int64_t tr = dfs(e.to, sink, std::min(pushed, rem));
                if (tr > 0) {
                    e.flow += tr;
                    adj_[e.to][e.rev].flow -= tr;
                    return tr;
                }
            }
        }
        return 0;
    }

    std::size_t n_ = 0;
    std::vector<std::vector<DinicEdge>> adj_;
    std::vector<std::int64_t> level_;
    std::vector<std::size_t> ptr_;
};

// --- Bipartite Matching Application: Mice & Owls ---

struct Point2D {
    std::int64_t x = 0;
    std::int64_t y = 0;
};

struct OwlHole {
    Point2D pos{};
    std::int64_t capacity = 0;
};

namespace detail {

struct Uint128 {
    std::uint64_t hi = 0;
    std::uint64_t lo = 0;
};

[[nodiscard]] constexpr Uint128 mul_u64(std::uint64_t x, std::uint64_t y) noexcept {
    constexpr std::uint64_t kMask = 0xFFFFFFFFULL;
    const std::uint64_t x_lo = x & kMask;
    const std::uint64_t x_hi = x >> 32;
    const std::uint64_t y_lo = y & kMask;
    const std::uint64_t y_hi = y >> 32;

    const std::uint64_t p0 = x_lo * y_lo;
    const std::uint64_t p1 = x_lo * y_hi;
    const std::uint64_t p2 = x_hi * y_lo;
    const std::uint64_t p3 = x_hi * y_hi;

    const std::uint64_t mid = (p0 >> 32) + (p1 & kMask) + (p2 & kMask);
    const std::uint64_t hi = p3 + (p1 >> 32) + (p2 >> 32) + (mid >> 32);
    const std::uint64_t lo = (mid << 32) | (p0 & kMask);
    return Uint128{hi, lo};
}

[[nodiscard]] constexpr bool within_radius(Point2D a, Point2D b, std::int64_t radius) noexcept {
    const std::uint64_t adx = (a.x >= b.x)
        ? (static_cast<std::uint64_t>(a.x) - static_cast<std::uint64_t>(b.x))
        : (static_cast<std::uint64_t>(b.x) - static_cast<std::uint64_t>(a.x));
    const std::uint64_t ady = (a.y >= b.y)
        ? (static_cast<std::uint64_t>(a.y) - static_cast<std::uint64_t>(b.y))
        : (static_cast<std::uint64_t>(b.y) - static_cast<std::uint64_t>(a.y));
    const std::uint64_t r = static_cast<std::uint64_t>(radius);
    if (adx > r || ady > r) {
        return false;
    }
    const Uint128 dx2 = mul_u64(adx, adx);
    const Uint128 dy2 = mul_u64(ady, ady);
    const Uint128 r2 = mul_u64(r, r);
    const std::uint64_t sum_lo = dx2.lo + dy2.lo;
    const std::uint64_t carry = (sum_lo < dx2.lo) ? 1ULL : 0ULL;
    const std::uint64_t sum_hi = dx2.hi + dy2.hi + carry;
    return (sum_hi < r2.hi) || (sum_hi == r2.hi && sum_lo <= r2.lo);
}

} // namespace detail

// Computes the maximum number of mice that can reach safe holes within Euclidean distance <= radius.
// Reduces to bipartite maximum flow solved by Dinic's algorithm in O(E * sqrt(V)) time.
[[nodiscard]] inline std::int64_t solve_mice_and_owls(
    const std::vector<Point2D>& mice,
    const std::vector<OwlHole>& holes,
    std::int64_t radius) {
    if (radius < 0) {
        throw std::invalid_argument("solve_mice_and_owls: radius must be non-negative");
    }
    for (const auto& hole : holes) {
        if (hole.capacity < 0) {
            throw std::invalid_argument("solve_mice_and_owls: hole capacity must be non-negative");
        }
    }
    if (mice.empty() || holes.empty()) {
        return 0;
    }

    const std::size_t m = mice.size();
    const std::size_t h = holes.size();
    const std::size_t source = 0;
    const std::size_t sink = m + h + 1;

    Dinic dinic(sink + 1);
    for (std::size_t i = 0; i < m; ++i) {
        dinic.add_edge(source, 1 + i, 1);
        for (std::size_t j = 0; j < h; ++j) {
            if (holes[j].capacity > 0 && detail::within_radius(mice[i], holes[j].pos, radius)) {
                dinic.add_edge(1 + i, 1 + m + j, 1);
            }
        }
    }
    for (std::size_t j = 0; j < h; ++j) {
        if (holes[j].capacity > 0) {
            dinic.add_edge(1 + m + j, sink, holes[j].capacity);
        }
    }
    return dinic.max_flow(source, sink);
}

} // namespace algo::graph

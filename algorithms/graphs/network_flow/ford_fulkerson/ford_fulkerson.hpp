#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

namespace algo::graph {

struct FordFulkersonEdge {
    std::size_t to = 0;
    std::size_t rev = 0;       // index of reverse residual edge in adj[to]
    std::int64_t cap = 0;
    std::int64_t flow = 0;

    [[nodiscard]] constexpr std::int64_t remaining() const noexcept { return cap - flow; }
};

// Ford-Fulkerson Maximum Flow via DFS augmenting paths and residual graph undo edges.
// Time complexity: O(E * f*) for integer capacities; space complexity: O(V + E).
// Uses flat index-based residual edges (zero shared_ptr cycles/leaks) and 64-bit capacities.
class FordFulkerson {
public:
    explicit FordFulkerson(std::size_t num_vertices)
        : n_(num_vertices), adj_(num_vertices), visited_(num_vertices, 0) {}

    void add_edge(std::size_t from, std::size_t to, std::int64_t capacity) {
        check_vertex(from);
        check_vertex(to);
        if (capacity < 0) {
            throw std::invalid_argument("FordFulkerson::add_edge: capacity must be non-negative");
        }
        if (from == to || capacity == 0) {
            return;
        }
        const std::size_t fwd_idx = adj_[from].size();
        const std::size_t rev_idx = adj_[to].size();
        adj_[from].push_back(FordFulkersonEdge{to, rev_idx, capacity, 0});
        adj_[to].push_back(FordFulkersonEdge{from, fwd_idx, 0, 0});
    }

    // Resets all edge flows to 0 and computes the exact maximum s-t flow.
    [[nodiscard]] std::int64_t max_flow(std::size_t source, std::size_t sink) {
        check_vertex(source);
        check_vertex(sink);
        if (source == sink) {
            throw std::invalid_argument("FordFulkerson::max_flow: source and sink must differ");
        }
        reset_flows();

        constexpr std::int64_t kInf = std::numeric_limits<std::int64_t>::max();
        std::int64_t total_flow = 0;

        while (true) {
            next_visit_token();
            const std::int64_t pushed = dfs(source, sink, kInf);
            if (pushed == 0) {
                break;
            }
            if (pushed > kInf - total_flow) {
                reset_flows();
                throw std::overflow_error("FordFulkerson::max_flow: total flow overflows int64_t");
            }
            total_flow += pushed;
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
    [[nodiscard]] const std::vector<std::vector<FordFulkersonEdge>>& graph() const noexcept { return adj_; }

private:
    void check_vertex(std::size_t v) const {
        if (v >= n_) {
            throw std::out_of_range("FordFulkerson: vertex index out of range");
        }
    }

    void reset_flows() noexcept {
        for (auto& edges : adj_) {
            for (auto& e : edges) {
                e.flow = 0;
            }
        }
    }

    void next_visit_token() noexcept {
        if (visit_token_ == std::numeric_limits<std::uint32_t>::max()) {
            std::fill(visited_.begin(), visited_.end(), 0U);
            visit_token_ = 1U;
        } else {
            ++visit_token_;
        }
    }

    std::int64_t dfs(std::size_t u, std::size_t sink, std::int64_t pushed) {
        if (u == sink) {
            return pushed;
        }
        visited_[u] = visit_token_;
        for (auto& e : adj_[u]) {
            const std::int64_t rem = e.remaining();
            if (rem > 0 && visited_[e.to] != visit_token_) {
                const std::int64_t bottleneck = dfs(e.to, sink, std::min(pushed, rem));
                if (bottleneck > 0) {
                    e.flow += bottleneck;
                    adj_[e.to][e.rev].flow -= bottleneck;
                    return bottleneck;
                }
            }
        }
        return 0;
    }

    std::size_t n_ = 0;
    std::vector<std::vector<FordFulkersonEdge>> adj_;
    std::vector<std::uint32_t> visited_;
    std::uint32_t visit_token_ = 0;
};

} // namespace algo::graph

#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

namespace algo::graph {

struct CapacityScalingEdge {
    std::size_t to = 0;
    std::size_t rev = 0;
    std::int64_t cap = 0;
    std::int64_t flow = 0;

    [[nodiscard]] constexpr std::int64_t remaining() const noexcept { return cap - flow; }
};

// Capacity Scaling Maximum Flow: prioritizes augmenting paths with bottleneck >= Delta,
// halving Delta from the largest power of two <= max_cap down to 1.
// Time complexity: O(E^2 * log(U)) (weakly polynomial); space complexity: O(V + E).
class CapacityScaling {
public:
    explicit CapacityScaling(std::size_t num_vertices)
        : n_(num_vertices), adj_(num_vertices), visited_(num_vertices, 0) {}

    void add_edge(std::size_t from, std::size_t to, std::int64_t capacity) {
        check_vertex(from);
        check_vertex(to);
        if (capacity < 0) {
            throw std::invalid_argument("CapacityScaling::add_edge: capacity must be non-negative");
        }
        if (from == to || capacity == 0) {
            return;
        }
        max_cap_ = std::max(max_cap_, capacity);
        const std::size_t fwd_idx = adj_[from].size();
        const std::size_t rev_idx = adj_[to].size();
        adj_[from].push_back(CapacityScalingEdge{to, rev_idx, capacity, 0});
        adj_[to].push_back(CapacityScalingEdge{from, fwd_idx, 0, 0});
    }

    // Resets all flows to 0 and computes exact maximum s-t flow in O(E^2 * log(U)).
    [[nodiscard]] std::int64_t max_flow(std::size_t source, std::size_t sink) {
        check_vertex(source);
        check_vertex(sink);
        if (source == sink) {
            throw std::invalid_argument("CapacityScaling::max_flow: source and sink must differ");
        }
        reset_flows();
        if (max_cap_ == 0) {
            return 0;
        }

        constexpr std::int64_t kInf = std::numeric_limits<std::int64_t>::max();
        std::int64_t delta =
            static_cast<std::int64_t>(std::bit_floor(static_cast<std::uint64_t>(max_cap_)));
        std::int64_t total_flow = 0;

        for (; delta > 0; delta >>= 1) {
            while (true) {
                next_visit_token();
                const std::int64_t pushed = dfs(source, sink, kInf, delta);
                if (pushed == 0) {
                    break;
                }
                if (pushed > kInf - total_flow) {
                    reset_flows();
                    throw std::overflow_error("CapacityScaling::max_flow: total flow overflows int64_t");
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
    [[nodiscard]] const std::vector<std::vector<CapacityScalingEdge>>& graph() const noexcept {
        return adj_;
    }

private:
    void check_vertex(std::size_t v) const {
        if (v >= n_) {
            throw std::out_of_range("CapacityScaling: vertex index out of range");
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

    std::int64_t dfs(std::size_t u, std::size_t sink, std::int64_t pushed, std::int64_t delta) {
        if (u == sink) {
            return pushed;
        }
        visited_[u] = visit_token_;
        for (auto& e : adj_[u]) {
            const std::int64_t rem = e.remaining();
            if (rem >= delta && visited_[e.to] != visit_token_) {
                const std::int64_t bottleneck = dfs(e.to, sink, std::min(pushed, rem), delta);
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
    std::int64_t max_cap_ = 0;
    std::vector<std::vector<CapacityScalingEdge>> adj_;
    std::vector<std::uint32_t> visited_;
    std::uint32_t visit_token_ = 0;
};

} // namespace algo::graph

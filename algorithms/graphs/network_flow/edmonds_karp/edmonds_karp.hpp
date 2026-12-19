#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

namespace algo::graph {

struct EdmondsKarpEdge {
    std::size_t to = 0;
    std::size_t rev = 0;
    std::int64_t cap = 0;
    std::int64_t flow = 0;

    [[nodiscard]] constexpr std::int64_t remaining() const noexcept { return cap - flow; }
};

// Edmonds-Karp Maximum Flow: Ford-Fulkerson using BFS shortest augmenting paths (fewest edges).
// Strongly polynomial O(V * E^2) time regardless of capacity magnitude; O(V + E) space.
class EdmondsKarp {
public:
    explicit EdmondsKarp(std::size_t num_vertices) : n_(num_vertices), adj_(num_vertices) {}

    void add_edge(std::size_t from, std::size_t to, std::int64_t capacity) {
        check_vertex(from);
        check_vertex(to);
        if (capacity < 0) {
            throw std::invalid_argument("EdmondsKarp::add_edge: capacity must be non-negative");
        }
        if (from == to || capacity == 0) {
            return;
        }
        const std::size_t fwd_idx = adj_[from].size();
        const std::size_t rev_idx = adj_[to].size();
        adj_[from].push_back(EdmondsKarpEdge{to, rev_idx, capacity, 0});
        adj_[to].push_back(EdmondsKarpEdge{from, fwd_idx, 0, 0});
    }

    // Resets all flows to 0 and computes exact maximum s-t flow in O(V * E^2) worst-case time.
    [[nodiscard]] std::int64_t max_flow(std::size_t source, std::size_t sink) {
        check_vertex(source);
        check_vertex(sink);
        if (source == sink) {
            throw std::invalid_argument("EdmondsKarp::max_flow: source and sink must differ");
        }
        reset_flows();

        constexpr std::int64_t kInf = std::numeric_limits<std::int64_t>::max();
        constexpr std::size_t kNone = std::numeric_limits<std::size_t>::max();

        std::vector<std::size_t> parent_node(n_, kNone);
        std::vector<std::size_t> parent_edge(n_, kNone);
        std::vector<std::size_t> bfs_q;
        bfs_q.reserve(n_);
        std::int64_t total_flow = 0;

        while (true) {
            std::fill(parent_node.begin(), parent_node.end(), kNone);
            bfs_q.clear();
            parent_node[source] = source;
            bfs_q.push_back(source);

            for (std::size_t head = 0; head < bfs_q.size() && parent_node[sink] == kNone; ++head) {
                const std::size_t u = bfs_q[head];
                for (std::size_t i = 0; i < adj_[u].size(); ++i) {
                    const auto& e = adj_[u][i];
                    if (parent_node[e.to] == kNone && e.remaining() > 0) {
                        parent_node[e.to] = u;
                        parent_edge[e.to] = i;
                        if (e.to == sink) {
                            break;
                        }
                        bfs_q.push_back(e.to);
                    }
                }
            }

            if (parent_node[sink] == kNone) {
                break;
            }

            std::int64_t bottleneck = kInf;
            for (std::size_t v = sink; v != source; v = parent_node[v]) {
                const auto& e = adj_[parent_node[v]][parent_edge[v]];
                bottleneck = std::min(bottleneck, e.remaining());
            }

            if (bottleneck > kInf - total_flow) {
                reset_flows();
                throw std::overflow_error("EdmondsKarp::max_flow: total flow overflows int64_t");
            }

            for (std::size_t v = sink; v != source; v = parent_node[v]) {
                const std::size_t u = parent_node[v];
                auto& e = adj_[u][parent_edge[v]];
                e.flow += bottleneck;
                adj_[v][e.rev].flow -= bottleneck;
            }
            total_flow += bottleneck;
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
    [[nodiscard]] const std::vector<std::vector<EdmondsKarpEdge>>& graph() const noexcept { return adj_; }

private:
    void check_vertex(std::size_t v) const {
        if (v >= n_) {
            throw std::out_of_range("EdmondsKarp: vertex index out of range");
        }
    }

    void reset_flows() noexcept {
        for (auto& edges : adj_) {
            for (auto& e : edges) {
                e.flow = 0;
            }
        }
    }

    std::size_t n_ = 0;
    std::vector<std::vector<EdmondsKarpEdge>> adj_;
};

} // namespace algo::graph

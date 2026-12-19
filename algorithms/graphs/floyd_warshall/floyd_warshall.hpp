#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {

struct WeightedEdge {
    std::size_t u = 0;
    std::size_t v = 0;
    std::int64_t weight = 0;
};

enum class PathStatus : std::uint8_t {
    Found = 0,
    Unreachable = 1,
    NegativeCycle = 2
};

struct ReconstructedPath {
    PathStatus status = PathStatus::Unreachable;
    std::int64_t distance = 0;
    std::vector<std::size_t> vertices;
};

// All-Pairs Shortest Paths (Floyd-Warshall) in O(V^3) time and O(V^2) space.
// Handles negative edge weights, propagates negative cycles cleanly without signed underflow,
// and supports safe O(V) shortest-path reconstruction.
class FloydWarshall {
public:
    static constexpr std::int64_t kInf = (std::int64_t{1} << 60);
    static constexpr std::int64_t kNegInf = -(std::int64_t{1} << 60);

    FloydWarshall(std::size_t num_vertices, const std::vector<WeightedEdge>& edges)
        : n_(num_vertices),
          dist_(num_vertices, std::vector<std::int64_t>(num_vertices, kInf)),
          next_(num_vertices, std::vector<std::size_t>(num_vertices, kNoNext)) {

        for (std::size_t i = 0; i < n_; ++i) {
            dist_[i][i] = 0;
            next_[i][i] = i;
        }

        for (const auto& e : edges) {
            if (e.u >= n_ || e.v >= n_) {
                throw std::out_of_range("FloydWarshall: vertex index out of range");
            }
            if (e.weight <= kNegInf || e.weight >= kInf) {
                throw std::invalid_argument("FloydWarshall: edge weight exceeds safe sentinel bounds");
            }
            if (e.weight < dist_[e.u][e.v]) {
                dist_[e.u][e.v] = e.weight;
                next_[e.u][e.v] = e.v;
            }
        }

        solve();
    }

    [[nodiscard]] std::int64_t distance(std::size_t u, std::size_t v) const {
        check_vertex(u);
        check_vertex(v);
        return dist_[u][v];
    }

    [[nodiscard]] bool has_negative_cycle() const noexcept { return has_neg_cycle_; }
    [[nodiscard]] std::size_t num_vertices() const noexcept { return n_; }

    [[nodiscard]] ReconstructedPath reconstruct_path(std::size_t u, std::size_t v) const {
        check_vertex(u);
        check_vertex(v);

        if (dist_[u][v] == kInf) {
            return ReconstructedPath{PathStatus::Unreachable, kInf, {}};
        }
        if (dist_[u][v] == kNegInf) {
            return ReconstructedPath{PathStatus::NegativeCycle, kNegInf, {}};
        }

        std::vector<std::size_t> path;
        std::size_t cur = u;
        path.push_back(cur);

        for (std::size_t steps = 0; cur != v && steps < n_; ++steps) {
            cur = next_[cur][v];
            if (cur == kNoNext || dist_[cur][v] == kNegInf) {
                return ReconstructedPath{PathStatus::NegativeCycle, kNegInf, {}};
            }
            path.push_back(cur);
        }

        if (cur != v) {
            return ReconstructedPath{PathStatus::NegativeCycle, kNegInf, {}};
        }
        return ReconstructedPath{PathStatus::Found, dist_[u][v], std::move(path)};
    }

private:
    static constexpr std::size_t kNoNext = std::numeric_limits<std::size_t>::max();

    void check_vertex(std::size_t u) const {
        if (u >= n_) {
            throw std::out_of_range("FloydWarshall: vertex index out of range");
        }
    }

    void solve() {
        // Phase 1: Standard DP relaxation clamped strictly inside (kNegInf, kInf) to prevent int64
        // overflow/underflow while keeping kNegInf exclusively for genuine Phase 2 negative cycles.
        for (std::size_t k = 0; k < n_; ++k) {
            for (std::size_t i = 0; i < n_; ++i) {
                if (dist_[i][k] == kInf) continue;
                for (std::size_t j = 0; j < n_; ++j) {
                    if (dist_[k][j] == kInf) continue;
                    const std::int64_t cand = std::clamp(dist_[i][k] + dist_[k][j], kNegInf + 1, kInf - 1);
                    if (cand < dist_[i][j]) {
                        dist_[i][j] = cand;
                        next_[i][j] = next_[i][k];
                    }
                }
            }
        }

        // Phase 2: Exact negative-cycle detection and propagation (never adds kNegInf + negative!).
        for (std::size_t k = 0; k < n_; ++k) {
            if (dist_[k][k] < 0) {
                has_neg_cycle_ = true;
                for (std::size_t i = 0; i < n_; ++i) {
                    if (dist_[i][k] == kInf) continue;
                    for (std::size_t j = 0; j < n_; ++j) {
                        if (dist_[k][j] == kInf) continue;
                        dist_[i][j] = kNegInf;
                        next_[i][j] = kNoNext;
                    }
                }
            }
        }
    }

    std::size_t n_ = 0;
    bool has_neg_cycle_ = false;
    std::vector<std::vector<std::int64_t>> dist_;
    std::vector<std::vector<std::size_t>> next_;
};

} // namespace algo::graph

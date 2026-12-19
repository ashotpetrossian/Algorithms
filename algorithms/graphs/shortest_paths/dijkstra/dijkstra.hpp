#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace algo::graph {

struct DijkstraEdge {
    std::size_t u = 0;
    std::size_t v = 0;
    std::int64_t weight = 0;
};

struct DijkstraResult {
    static constexpr std::int64_t kInf = std::numeric_limits<std::int64_t>::max();
    static constexpr std::size_t kNoParent = std::numeric_limits<std::size_t>::max();

    std::size_t source = 0;
    std::vector<std::int64_t> distances;
    std::vector<std::size_t> parent;

    [[nodiscard]] bool is_reachable(std::size_t target) const {
        if (target >= distances.size()) {
            throw std::out_of_range("DijkstraResult::is_reachable: target vertex out of range");
        }
        return distances[target] != kInf;
    }

    [[nodiscard]] std::optional<std::vector<std::size_t>> reconstruct_path(std::size_t target) const {
        if (target >= distances.size()) {
            throw std::out_of_range("DijkstraResult::reconstruct_path: target vertex out of range");
        }
        if (parent.size() != distances.size()) {
            throw std::invalid_argument("DijkstraResult::reconstruct_path: parent size mismatch");
        }
        if (distances[target] == kInf) {
            return std::nullopt;
        }
        std::vector<std::size_t> path;
        for (std::size_t cur = target; cur != kNoParent; cur = parent[cur]) {
            if (cur >= parent.size() || path.size() >= distances.size()) {
                throw std::logic_error("DijkstraResult::reconstruct_path: invalid parent chain");
            }
            path.push_back(cur);
            if (cur == source) {
                break;
            }
        }
        if (path.empty() || path.back() != source) {
            throw std::logic_error("DijkstraResult::reconstruct_path: path does not reach source");
        }
        std::reverse(path.begin(), path.end());
        return path;
    }
};

// Single-Source Shortest Paths (Dijkstra's Algorithm) in O((V + E) log V) time and O(V + E) space.
// Requires non-negative edge weights (throws std::invalid_argument on weight < 0).
// Uses lazy deletion on a binary min-heap and overflow-checked 64-bit distance accumulation.
[[nodiscard]] inline DijkstraResult dijkstra(
    std::size_t num_vertices,
    const std::vector<DijkstraEdge>& edges,
    std::size_t source,
    bool directed = true) {

    if (source >= num_vertices) {
        throw std::out_of_range("dijkstra: source vertex out of range");
    }

    std::vector<std::vector<std::pair<std::size_t, std::int64_t>>> adj(num_vertices);
    for (const auto& e : edges) {
        if (e.u >= num_vertices || e.v >= num_vertices) {
            throw std::out_of_range("dijkstra: edge vertex out of range");
        }
        if (e.weight < 0) {
            throw std::invalid_argument("dijkstra: negative edge weights are not allowed");
        }
        adj[e.u].emplace_back(e.v, e.weight);
        if (!directed && e.u != e.v) {
            adj[e.v].emplace_back(e.u, e.weight);
        }
    }

    constexpr std::int64_t kInf = DijkstraResult::kInf;
    constexpr std::size_t kNoParent = DijkstraResult::kNoParent;

    std::vector<std::int64_t> dist(num_vertices, kInf);
    std::vector<std::size_t> parent(num_vertices, kNoParent);
    dist[source] = 0;

    using HeapEntry = std::pair<std::int64_t, std::size_t>;
    std::priority_queue<HeapEntry, std::vector<HeapEntry>, std::greater<>> pq;
    pq.emplace(0, source);

    while (!pq.empty()) {
        const auto [d, u] = pq.top();
        pq.pop();

        // Skip stale heap entries before touching adjacency lists.
        if (d > dist[u]) {
            continue;
        }

        for (const auto& [v, w] : adj[u]) {
            // Reject distances >= kInf because kInf is reserved as the unreachable sentinel.
            if (w >= kInf - d) {
                throw std::overflow_error("dijkstra: path distance overflows int64_t");
            }
            if (d + w < dist[v]) {
                dist[v] = d + w;
                parent[v] = u;
                pq.emplace(dist[v], v);
            }
        }
    }

    return DijkstraResult{source, std::move(dist), std::move(parent)};
}

} // namespace algo::graph

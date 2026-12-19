#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace algo::graph {

// Checks whether a sequence of vertex degrees can be realized as a simple undirected graph
// (no self-loops, no parallel edges) using the Erdos-Gallai theorem in O(n) time and O(n) space.
// Does not mutate the input sequence; rejects negative degrees, degrees >= n, and odd degree sums.
[[nodiscard]] inline bool is_graphical_sequence(std::span<const int> degrees) {
    const std::size_t n = degrees.size();
    if (n == 0) {
        return true;
    }

    // Validate bounds [0, n - 1], accumulate sum in 64-bit, and build counting-sort histogram.
    std::vector<std::size_t> freq(n, 0);
    std::int64_t total_degree = 0;
    for (int deg : degrees) {
        if (deg < 0 || static_cast<std::size_t>(deg) >= n) {
            return false;
        }
        total_degree += deg;
        ++freq[static_cast<std::size_t>(deg)];
    }

    // Handshaking lemma: sum of degrees in any undirected graph must be even.
    if (total_degree % 2 != 0) {
        return false;
    }
    if (total_degree == 0) {
        return true;
    }

    // Counting sort into non-increasing order in O(n).
    std::vector<int> sorted;
    sorted.reserve(n);
    for (std::size_t val = n; val-- > 0;) {
        for (std::size_t c = 0; c < freq[val]; ++c) {
            sorted.push_back(static_cast<int>(val));
        }
    }

    // suffix_sum[i] = sum_{j=i}^{n-1} sorted[j]
    std::vector<std::int64_t> suffix_sum(n + 1, 0);
    for (std::size_t i = n; i-- > 0;) {
        suffix_sum[i] = suffix_sum[i + 1] + sorted[i];
    }

    // Two-pointer verification of the Erdos-Gallai inequality for k = 1..n:
    //   sum_{i=0}^{k-1} sorted[i] <= k*(k - 1) + sum_{i=k}^{n-1} min(sorted[i], k)
    // Pointer w maintains the boundary where sorted[i] >= k for i < w and sorted[i] < k for i >= w.
    std::int64_t prefix_sum = 0;
    std::size_t w = n;
    for (std::size_t k = 1; k <= n; ++k) {
        prefix_sum += sorted[k - 1];
        const auto k64 = static_cast<std::int64_t>(k);
        while (w > 0 && static_cast<std::int64_t>(sorted[w - 1]) < k64) {
            --w;
        }

        const std::size_t split = std::max(w, k);
        const std::int64_t clipped_count = static_cast<std::int64_t>(split - k);
        const std::int64_t rhs = k64 * (k64 - 1) + k64 * clipped_count + suffix_sum[split];
        if (prefix_sum > rhs) {
            return false;
        }
    }

    return true;
}

} // namespace algo::graph

#pragma once

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <vector>

namespace algo::strings {

// Computes the Z-array in O(n) time: z[0] = 0, and for i >= 1,
// z[i] is the length of the longest common prefix of s and s.substr(i).
[[nodiscard]] inline std::vector<std::size_t> compute_z(std::string_view s) {
    const std::size_t n = s.size();
    std::vector<std::size_t> z(n, 0);
    std::size_t l = 0;
    std::size_t r = 0;

    for (std::size_t i = 1; i < n; ++i) {
        std::size_t k = (i < r) ? std::min(r - i, z[i - l]) : 0;
        while (i + k < n && s[k] == s[i + k]) {
            ++k;
        }
        z[i] = k;
        if (i + k > r) {
            l = i;
            r = i + k;
        }
    }
    return z;
}

// Delimiter-free Z-algorithm exact search in O(n + m) time and O(m) extra space.
// Safe for arbitrary byte sequences (including '$' and '\0') because no sentinel is added.
[[nodiscard]] inline std::vector<std::size_t> z_search(std::string_view text,
                                                       std::string_view pattern) {
    std::vector<std::size_t> matches;
    const std::size_t n = text.size();
    const std::size_t m = pattern.size();
    if (m == 0 || m > n) {
        return matches;
    }

    const std::vector<std::size_t> pz = compute_z(pattern);
    std::size_t l = 0;
    std::size_t r = 0;
    const std::size_t last_start = n - m;

    for (std::size_t i = 0; i <= last_start; ++i) {
        std::size_t k = (i < r) ? std::min(r - i, pz[i - l]) : 0;
        while (k < m && text[i + k] == pattern[k]) {
            ++k;
        }
        if (k == m) {
            matches.push_back(i);
        }
        if (i + k > r) {
            l = i;
            r = i + k;
        }
    }
    return matches;
}

} // namespace algo::strings

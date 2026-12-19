#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

namespace algo::strings {

// Computes the KMP prefix function (`lps[i]` = length of the longest proper prefix of
// `pattern[0..i]` that is also a suffix) in O(m) worst-case time.
[[nodiscard]] inline std::vector<std::size_t> compute_lps(std::string_view pattern) {
    const std::size_t m = pattern.size();
    std::vector<std::size_t> lps(m, 0);
    std::size_t len = 0;
    for (std::size_t i = 1; i < m; ++i) {
        while (len > 0 && pattern[i] != pattern[len]) {
            len = lps[len - 1];
        }
        if (pattern[i] == pattern[len]) {
            ++len;
            lps[i] = len;
        }
    }
    return lps;
}

// Finds all 0-based starting indices (including overlapping occurrences) of `pattern`
// in `text` in O(n + m) worst-case time. Returns empty if `pattern` is empty or longer.
[[nodiscard]] inline std::vector<std::size_t> kmp_search(std::string_view text,
                                                         std::string_view pattern) {
    const std::size_t n = text.size();
    const std::size_t m = pattern.size();
    if (m == 0 || m > n) {
        return {};
    }

    const std::vector<std::size_t> lps = compute_lps(pattern);
    std::vector<std::size_t> matches;
    std::size_t j = 0;
    for (std::size_t i = 0; i < n; ++i) {
        while (j > 0 && text[i] != pattern[j]) {
            j = lps[j - 1];
        }
        if (text[i] == pattern[j]) {
            ++j;
            if (j == m) {
                matches.push_back(i + 1 - m);
                j = lps[j - 1]; // continue via longest border for overlapping matches
            }
        }
    }
    return matches;
}

} // namespace algo::strings

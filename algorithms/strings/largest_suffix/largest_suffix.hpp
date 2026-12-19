#pragma once

#include <algorithm>
#include <cstddef>
#include <string_view>

namespace algo::strings {

// Returns the starting index of the lexicographically largest suffix of `s` in O(n) time and O(1) space.
// Compares bytes as unsigned char so ordering strictly matches std::string_view::operator>.
// Returns 0 for empty strings.
[[nodiscard]] constexpr std::size_t largest_suffix_index(std::string_view s) noexcept {
    const std::size_t n = s.size();
    if (n <= 1) {
        return 0;
    }

    std::size_t i = 0;
    std::size_t j = 1;
    std::size_t k = 0;

    while (j + k < n) {
        const auto a = static_cast<unsigned char>(s[i + k]);
        const auto b = static_cast<unsigned char>(s[j + k]);
        if (a == b) {
            ++k;
        } else if (a < b) {
            // Every suffix starting in [i, i + k] is strictly beaten by its counterpart in [j, j + k].
            // Indices in (i, j) were already eliminated, so advance past both [i, i + k] and j.
            i = std::max(i + k + 1, j);
            j = i + 1;
            k = 0;
        } else {
            // Every suffix starting in [j, j + k] is strictly beaten by its counterpart in [i, i + k].
            j += k + 1;
            k = 0;
        }
    }
    return i;
}

// Zero-copy view of the lexicographically largest suffix of `s`.
[[nodiscard]] constexpr std::string_view largest_suffix(std::string_view s) noexcept {
    return s.substr(largest_suffix_index(s));
}

} // namespace algo::strings

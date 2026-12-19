#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace algo::numbers {

// Computes C(n, k) in k' = min(k, n - k) multiplicative steps (O(k' log k') time with GCD, O(1) space).
// Cancels gcd(numerator, denominator) and gcd(res, denominator) before multiplying to avoid intermediate overflow.
// Returns 0 if k < 0 or k > n; throws std::invalid_argument if n < 0 and std::overflow_error on uint64 overflow.
[[nodiscard]] inline std::uint64_t binomial(std::int64_t n, std::int64_t k) {
    if (n < 0) {
        throw std::invalid_argument("binomial: n must be non-negative");
    }
    if (k < 0 || k > n) {
        return 0;
    }

    const auto un = static_cast<std::uint64_t>(n);
    const std::uint64_t uk = std::min(static_cast<std::uint64_t>(k), un - static_cast<std::uint64_t>(k));
    std::uint64_t res = 1;

    for (std::uint64_t i = 1; i <= uk; ++i) {
        std::uint64_t num = un - uk + i;
        std::uint64_t den = i;

        // Reduce fraction before multiplying to prevent avoidable intermediate overflow.
        const std::uint64_t g1 = std::gcd(num, den);
        num /= g1;
        den /= g1;

        const std::uint64_t g2 = std::gcd(res, den);
        res /= g2; // Remaining denominator is always 1 since C(un - uk + i, i) is an integer.

        if (num > 0 && res > std::numeric_limits<std::uint64_t>::max() / num) {
            throw std::overflow_error("binomial: result exceeds uint64_t");
        }
        res *= num;
    }
    return res;
}

} // namespace algo::numbers

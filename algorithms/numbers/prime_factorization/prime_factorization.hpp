#pragma once

#include <bit>
#include <cstdint>
#include <vector>

namespace algo::numbers {

struct PrimeFactor {
    std::uint64_t prime = 0;
    std::uint32_t exponent = 0;

    [[nodiscard]] constexpr bool operator==(const PrimeFactor&) const noexcept = default;
};

// Trial division with wheel step 2: O(sqrt(n)) worst-case time, overflow-safe up to UINT64_MAX.
// Returns sorted (prime, exponent) pairs. Returns an empty vector for n < 2.
[[nodiscard]] inline std::vector<PrimeFactor> prime_factorize(std::uint64_t n) {
    std::vector<PrimeFactor> factors;
    if (n < 2) {
        return factors;
    }

    // Factor out all powers of 2 in O(1) so the main loop checks odd divisors only.
    if (const auto exp2 = static_cast<std::uint32_t>(std::countr_zero(n)); exp2 > 0) {
        n >>= exp2;
        factors.push_back(PrimeFactor{2, exp2});
    }

    // Use d <= n / d instead of d * d <= n to prevent integer overflow near UINT64_MAX.
    for (std::uint64_t d = 3; d <= n / d; d += 2) {
        if (n % d == 0) {
            std::uint32_t exp = 0;
            while (n % d == 0) {
                n /= d;
                ++exp;
            }
            factors.push_back(PrimeFactor{d, exp});
        }
    }

    if (n > 1) {
        factors.push_back(PrimeFactor{n, 1});
    }
    return factors;
}

// Deterministic 6k +/- 1 primality test in O(sqrt(n)) worst-case time, overflow-safe up to UINT64_MAX.
[[nodiscard]] constexpr bool is_prime(std::uint64_t n) noexcept {
    if (n < 2) {
        return false;
    }
    if (n == 2 || n == 3) {
        return true;
    }
    if (n % 2 == 0 || n % 3 == 0) {
        return false;
    }
    for (std::uint64_t d = 5; d <= n / d; d += 6) {
        if (n % d == 0 || n % (d + 2) == 0) {
            return false;
        }
    }
    return true;
}

} // namespace algo::numbers

#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>

namespace algo::numbers {

namespace detail {
// Computes |v| safely as uint64_t without UB even when v == INT64_MIN.
[[nodiscard]] constexpr std::uint64_t safe_abs(std::int64_t v) noexcept {
    if (v >= 0) return static_cast<std::uint64_t>(v);
    return static_cast<std::uint64_t>(-(v + 1)) + std::uint64_t{1};
}

// Unsigned Euclidean GCD kernel shared by gcd and lcm.
[[nodiscard]] constexpr std::uint64_t gcd_u64(std::uint64_t x, std::uint64_t y) noexcept {
    while (y != 0) {
        x %= y;
        std::swap(x, y);
    }
    return x;
}
} // namespace detail

// Iterative Euclidean algorithm: returns non-negative gcd(|a|, |b|) in O(log min(|a|, |b|)).
[[nodiscard]] constexpr std::uint64_t gcd(std::int64_t a, std::int64_t b) noexcept {
    return detail::gcd_u64(detail::safe_abs(a), detail::safe_abs(b));
}

// Computes lcm(|a|, |b|) safely; returns 0 if either input is 0, throws on uint64_t overflow.
[[nodiscard]] constexpr std::uint64_t lcm(std::int64_t a, std::int64_t b) {
    const std::uint64_t ua = detail::safe_abs(a);
    const std::uint64_t ub = detail::safe_abs(b);
    if (ua == 0 || ub == 0) return 0;
    const std::uint64_t g = detail::gcd_u64(ua, ub);
    const std::uint64_t reduced = ua / g;
    if (reduced > std::numeric_limits<std::uint64_t>::max() / ub) {
        throw std::overflow_error("lcm: result exceeds uint64_t");
    }
    return reduced * ub;
}

struct ExtendedGcdResult {
    std::int64_t g = 0; // non-negative gcd(|a|, |b|)
    std::int64_t x = 0; // Bezout coefficient satisfying a*x + b*y == g
    std::int64_t y = 0;

    bool operator==(const ExtendedGcdResult&) const = default;
};

// Iterative Extended Euclidean algorithm: finds g >= 0 and (x, y) such that a*x + b*y = g.
[[nodiscard]] constexpr ExtendedGcdResult extended_gcd(std::int64_t a, std::int64_t b) {
    if (a == std::numeric_limits<std::int64_t>::min() ||
        b == std::numeric_limits<std::int64_t>::min()) {
        throw std::invalid_argument("extended_gcd: INT64_MIN not representable as signed positive gcd");
    }

    std::int64_t old_r = a, r = b;
    std::int64_t old_s = 1, s = 0;
    std::int64_t old_t = 0, t = 1;

    while (r != 0) {
        const std::int64_t q = old_r / r;
        const std::int64_t next_r = old_r - q * r;
        old_r = r;
        r = next_r;
        const std::int64_t next_s = old_s - q * s;
        old_s = s;
        s = next_s;
        const std::int64_t next_t = old_t - q * t;
        old_t = t;
        t = next_t;
    }

    if (old_r < 0) {
        old_r = -old_r;
        old_s = -old_s;
        old_t = -old_t;
    }
    return ExtendedGcdResult{old_r, old_s, old_t};
}

} // namespace algo::numbers

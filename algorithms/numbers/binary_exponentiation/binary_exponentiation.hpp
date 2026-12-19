#pragma once

#include <cstdint>
#include <stdexcept>

namespace algo::numbers {

// Computes (a * b) % mod without 64-bit overflow (uses __uint128_t when available).
[[nodiscard]] constexpr std::uint64_t mul_mod(std::uint64_t a,
                                              std::uint64_t b,
                                              std::uint64_t mod) noexcept {
    if (mod <= 1) {
        return 0;
    }
    a %= mod;
    b %= mod;
#if defined(__SIZEOF_INT128__)
    __extension__ using uint128_t = unsigned __int128;
    return static_cast<std::uint64_t>((static_cast<uint128_t>(a) * b) % mod);
#else
    std::uint64_t result = 0;
    while (b > 0) {
        if ((b & 1ULL) != 0ULL) {
            result = (result >= mod - a) ? (result - (mod - a)) : (result + a);
        }
        if (b > 1) {
            a = (a >= mod - a) ? (a - (mod - a)) : (a + a);
        }
        b >>= 1U;
    }
    return result;
#endif
}

// Computes (base^exp) % mod in O(log exp) time.
// Normalizes negative bases into [0, mod). Throws on exp < 0 or mod <= 0.
[[nodiscard]] inline std::int64_t mod_pow(std::int64_t base,
                                          std::int64_t exp,
                                          std::int64_t mod) {
    if (mod <= 0) {
        throw std::invalid_argument("mod_pow: modulus must be positive");
    }
    if (exp < 0) {
        throw std::invalid_argument("mod_pow: exponent must be non-negative");
    }
    if (mod == 1) {
        return 0;
    }

    const auto umod = static_cast<std::uint64_t>(mod);
    const std::int64_t rem = base % mod;
    std::uint64_t cur = static_cast<std::uint64_t>(rem < 0 ? rem + mod : rem);
    auto uexp = static_cast<std::uint64_t>(exp);
    std::uint64_t res = 1;

    while (uexp > 0) {
        if ((uexp & 1ULL) != 0ULL) {
            res = mul_mod(res, cur, umod);
        }
        if (uexp > 1) {
            cur = mul_mod(cur, cur, umod);
        }
        uexp >>= 1U;
    }
    return static_cast<std::int64_t>(res);
}

// Computes base^exp without modulus in O(log exp) time (caller ensures no overflow).
[[nodiscard]] constexpr std::int64_t int_pow(std::int64_t base, std::uint64_t exp) noexcept {
    std::int64_t res = 1;
    std::int64_t cur = base;
    while (exp > 0) {
        if ((exp & 1ULL) != 0ULL) {
            res *= cur;
        }
        if (exp > 1) {
            cur *= cur;
        }
        exp >>= 1U;
    }
    return res;
}

} // namespace algo::numbers

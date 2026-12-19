#pragma once

#include "../binary_exponentiation/binary_exponentiation.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace algo::numbers {

// Precomputes i! mod p and (i!)^-1 mod p for 0 <= i <= max_n in O(max_n + log p),
// enabling O(1) modular nCr and nPr queries. Requires prime modulus p > max_n.
class ModCombinatorics {
public:
    ModCombinatorics(std::size_t max_n, std::int64_t prime_mod = 1'000'000'007)
        : max_n_(max_n), mod_(prime_mod) {
        if (!is_prime_mod(prime_mod)) {
            throw std::invalid_argument("ModCombinatorics: modulus must be a prime >= 2");
        }
        if (max_n == std::numeric_limits<std::size_t>::max() ||
            static_cast<std::uint64_t>(max_n) >= static_cast<std::uint64_t>(prime_mod)) {
            throw std::invalid_argument("ModCombinatorics: max_n must be strictly less than prime modulus");
        }
        fact_.assign(max_n_ + 1, 1);
        inv_fact_.assign(max_n_ + 1, 1);

        const auto umod = static_cast<std::uint64_t>(mod_);
        // Forward pass: fact_[i] = i! mod p.
        for (std::size_t i = 1; i <= max_n_; ++i) {
            fact_[i] = static_cast<std::int64_t>(
                mul_mod(static_cast<std::uint64_t>(fact_[i - 1]), static_cast<std::uint64_t>(i), umod));
        }

        // Fermat's Little Theorem: (max_n!)^-1 = (max_n!)^(p - 2) mod p.
        inv_fact_[max_n_] = mod_pow(fact_[max_n_], mod_ - 2, mod_);

        // Backward pass: ((i - 1)!)^-1 = (i!)^-1 * i mod p in O(max_n).
        for (std::size_t i = max_n_; i > 0; --i) {
            inv_fact_[i - 1] = static_cast<std::int64_t>(
                mul_mod(static_cast<std::uint64_t>(inv_fact_[i]), static_cast<std::uint64_t>(i), umod));
        }
    }

    [[nodiscard]] std::int64_t factorial(std::size_t n) const {
        check_range(n);
        return fact_[n];
    }

    [[nodiscard]] std::int64_t inv_factorial(std::size_t n) const {
        check_range(n);
        return inv_fact_[n];
    }

    [[nodiscard]] std::int64_t nCr(std::size_t n, std::size_t r) const {
        check_range(n);
        if (r > n) return 0;
        const auto umod = static_cast<std::uint64_t>(mod_);
        const std::uint64_t t = mul_mod(static_cast<std::uint64_t>(fact_[n]),
                                        static_cast<std::uint64_t>(inv_fact_[r]), umod);
        return static_cast<std::int64_t>(
            mul_mod(t, static_cast<std::uint64_t>(inv_fact_[n - r]), umod));
    }

    [[nodiscard]] std::int64_t nPr(std::size_t n, std::size_t r) const {
        check_range(n);
        if (r > n) return 0;
        const auto umod = static_cast<std::uint64_t>(mod_);
        return static_cast<std::int64_t>(
            mul_mod(static_cast<std::uint64_t>(fact_[n]),
                    static_cast<std::uint64_t>(inv_fact_[n - r]), umod));
    }

    [[nodiscard]] std::size_t max_n() const noexcept { return max_n_; }
    [[nodiscard]] std::int64_t modulus() const noexcept { return mod_; }

private:
    void check_range(std::size_t n) const {
        if (n > max_n_) {
            throw std::out_of_range("ModCombinatorics: n exceeds precomputed max_n");
        }
    }

    [[nodiscard]] static constexpr std::uint64_t pow_mod_u64(
        std::uint64_t base, std::uint64_t exp, std::uint64_t mod) noexcept {
        if (mod <= 1) return 0;
        std::uint64_t res = 1;
        base %= mod;
        while (exp > 0) {
            if ((exp & 1ULL) != 0ULL) {
                res = mul_mod(res, base, mod);
            }
            if (exp > 1) {
                base = mul_mod(base, base, mod);
            }
            exp >>= 1U;
        }
        return res;
    }

    // Deterministic Miller-Rabin for all 64-bit integers (first 12 prime bases).
    [[nodiscard]] static bool is_prime_mod(std::int64_t p) noexcept {
        if (p < 2) return false;
        static constexpr std::array<std::uint64_t, 12> kBases = {
            2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};
        const auto u = static_cast<std::uint64_t>(p);
        for (const std::uint64_t base : kBases) {
            if (u == base) return true;
            if (u % base == 0) return false;
        }
        if (u < 41ULL * 41ULL) return true;

        std::uint64_t d = u - 1;
        unsigned s = 0;
        while ((d & 1ULL) == 0ULL) {
            d >>= 1U;
            ++s;
        }

        for (const std::uint64_t base : kBases) {
            std::uint64_t x = pow_mod_u64(base, d, u);
            if (x == 1 || x == u - 1) {
                continue;
            }
            bool passed = false;
            for (unsigned r = 1; r < s; ++r) {
                x = mul_mod(x, x, u);
                if (x == u - 1) {
                    passed = true;
                    break;
                }
                if (x == 1) {
                    return false;
                }
            }
            if (!passed) {
                return false;
            }
        }
        return true;
    }

    std::size_t max_n_;
    std::int64_t mod_;
    std::vector<std::int64_t> fact_;
    std::vector<std::int64_t> inv_fact_;
};

} // namespace algo::numbers

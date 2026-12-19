#include "factorials_mod_inverse.hpp"
#include "../binary_exponentiation/binary_exponentiation.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace algo::numbers {
namespace {

TEST(FactorialsModInverseTest, PrecomputesFactorialsAndInversesAccurately) {
    constexpr std::int64_t kMod = 1'000'000'007;
    ModCombinatorics comb(1000, kMod);

    EXPECT_EQ(comb.max_n(), std::size_t{1000});
    EXPECT_EQ(comb.modulus(), kMod);
    EXPECT_EQ(comb.factorial(0), 1);
    EXPECT_EQ(comb.factorial(5), 120);
    EXPECT_EQ(comb.inv_factorial(0), 1);

    // Every i! * (i!)^-1 must equal 1 mod kMod across prefixes and at max_n.
    for (std::size_t i = 0; i <= 50; ++i) {
        const std::int64_t prod = static_cast<std::int64_t>(
            mul_mod(static_cast<std::uint64_t>(comb.factorial(i)),
                    static_cast<std::uint64_t>(comb.inv_factorial(i)),
                    static_cast<std::uint64_t>(kMod)));
        EXPECT_EQ(prod, 1) << "Failed inverse identity at i=" << i;
    }
    const std::int64_t boundary_prod = static_cast<std::int64_t>(
        mul_mod(static_cast<std::uint64_t>(comb.factorial(1000)),
                static_cast<std::uint64_t>(comb.inv_factorial(1000)),
                static_cast<std::uint64_t>(kMod)));
    EXPECT_EQ(boundary_prod, 1);

    // Exact small-prime table for p = 11, max_n = 5.
    ModCombinatorics small(5, 11);
    EXPECT_EQ(small.factorial(4), 2);
    EXPECT_EQ(small.factorial(5), 10);
    EXPECT_EQ(small.inv_factorial(5), 10);
    EXPECT_EQ(small.inv_factorial(4), 6);
    EXPECT_EQ(small.inv_factorial(3), 2);
    EXPECT_EQ(small.inv_factorial(2), 6);
    EXPECT_EQ(small.inv_factorial(1), 1);
    EXPECT_EQ(small.inv_factorial(0), 1);
    EXPECT_EQ(small.nCr(5, 2), 10);
    EXPECT_EQ(small.nCr(4, 2), 6);
}

TEST(FactorialsModInverseTest, NcrAndNprMatchKnownCombinatorialValues) {
    constexpr std::int64_t kMod = 1'000'000'007;
    ModCombinatorics comb(1000, kMod);

    EXPECT_EQ(comb.nCr(0, 0), 1);
    EXPECT_EQ(comb.nPr(0, 0), 1);
    EXPECT_EQ(comb.nCr(0, 1), 0);
    EXPECT_EQ(comb.nPr(0, 1), 0);
    EXPECT_EQ(comb.nCr(5, 0), 1);
    EXPECT_EQ(comb.nCr(5, 5), 1);
    EXPECT_EQ(comb.nCr(5, 2), 10);
    EXPECT_EQ(comb.nCr(10, 4), 210);
    EXPECT_EQ(comb.nCr(5, 6), 0);
    EXPECT_EQ(comb.nPr(5, 0), 1);
    EXPECT_EQ(comb.nPr(5, 3), 60);
    EXPECT_EQ(comb.nPr(5, 5), 120);
    EXPECT_EQ(comb.nPr(5, 6), 0);

    // Pascal's identity, symmetry, and nPr == nCr * r! mod p.
    for (std::size_t n = 1; n <= 20; ++n) {
        for (std::size_t r = 1; r < n; ++r) {
            EXPECT_EQ(comb.nCr(n, r), (comb.nCr(n - 1, r - 1) + comb.nCr(n - 1, r)) % kMod);
            EXPECT_EQ(comb.nCr(n, r), comb.nCr(n, n - r));
            const std::int64_t perm = static_cast<std::int64_t>(
                mul_mod(static_cast<std::uint64_t>(comb.nCr(n, r)),
                        static_cast<std::uint64_t>(comb.factorial(r)),
                        static_cast<std::uint64_t>(kMod)));
            EXPECT_EQ(comb.nPr(n, r), perm);
        }
    }
    EXPECT_EQ(comb.nCr(1000, 500), (comb.nCr(999, 499) + comb.nCr(999, 500)) % kMod);
}

TEST(FactorialsModInverseTest, SupportsBoundaryAndLargePrimeModuli) {
    ModCombinatorics zero_mod2(0, 2);
    EXPECT_EQ(zero_mod2.factorial(0), 1);
    EXPECT_EQ(zero_mod2.inv_factorial(0), 1);
    EXPECT_EQ(zero_mod2.nCr(0, 0), 1);
    EXPECT_EQ(zero_mod2.nCr(0, 1), 0);

    ModCombinatorics one_mod2(1, 2);
    EXPECT_EQ(one_mod2.nCr(1, 0), 1);
    EXPECT_EQ(one_mod2.nCr(1, 1), 1);
    EXPECT_EQ(one_mod2.nPr(1, 1), 1);

    // 2^61 - 1 (Mersenne prime) verifies 64-bit Miller-Rabin and overflow-safe mul_mod.
    constexpr std::int64_t kMersenne61 = (std::int64_t{1} << 61) - 1;
    ModCombinatorics large_prime(50, kMersenne61);
    EXPECT_EQ(large_prime.nCr(10, 4), 210);
    const std::int64_t prod = static_cast<std::int64_t>(
        mul_mod(static_cast<std::uint64_t>(large_prime.factorial(50)),
                static_cast<std::uint64_t>(large_prime.inv_factorial(50)),
                static_cast<std::uint64_t>(kMersenne61)));
    EXPECT_EQ(prod, 1);
}

TEST(FactorialsModInverseTest, ValidatesPrimeModulusAndRangeBounds) {
    EXPECT_THROW(ModCombinatorics(10, 12), std::invalid_argument);
    EXPECT_THROW(ModCombinatorics(10, 561), std::invalid_argument);             // Carmichael number
    EXPECT_THROW(ModCombinatorics(10, std::int64_t{341'550'071'728'321}), std::invalid_argument); // 7-base SPRP
    EXPECT_THROW(ModCombinatorics(7, 7), std::invalid_argument);
    EXPECT_THROW(ModCombinatorics(8, 7), std::invalid_argument);
    EXPECT_THROW(ModCombinatorics(10, 1), std::invalid_argument);
    EXPECT_THROW(ModCombinatorics(10, 0), std::invalid_argument);
    EXPECT_THROW(ModCombinatorics(10, -7), std::invalid_argument);
    EXPECT_THROW(ModCombinatorics(std::numeric_limits<std::size_t>::max(), 7), std::invalid_argument);

    ModCombinatorics small(5, 13);
    EXPECT_THROW((void)small.factorial(6), std::out_of_range);
    EXPECT_THROW((void)small.inv_factorial(6), std::out_of_range);
    EXPECT_THROW((void)small.nCr(6, 2), std::out_of_range);
    EXPECT_THROW((void)small.nCr(6, 10), std::out_of_range);
    EXPECT_THROW((void)small.nPr(6, 2), std::out_of_range);
}

} // namespace
} // namespace algo::numbers

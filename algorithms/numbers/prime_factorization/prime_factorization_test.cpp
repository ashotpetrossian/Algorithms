#include "prime_factorization.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <vector>

namespace algo::numbers {
namespace {

static_assert(!is_prime(0));
static_assert(!is_prime(1));
static_assert(is_prime(2));
static_assert(is_prime(3));
static_assert(!is_prime(4));
static_assert(is_prime(5));
static_assert(!is_prime(25));
static_assert(!is_prime(49));
static_assert(is_prime(997));

TEST(PrimeFactorizationTest, EdgeCasesAndCompositeNumbers) {
    EXPECT_TRUE(prime_factorize(0).empty());
    EXPECT_TRUE(prime_factorize(1).empty());

    const std::vector<PrimeFactor> exp2 = {{2, 1}};
    EXPECT_EQ(prime_factorize(2), exp2);

    const std::vector<PrimeFactor> exp3 = {{3, 1}};
    EXPECT_EQ(prime_factorize(3), exp3);

    const std::vector<PrimeFactor> exp360 = {{2, 3}, {3, 2}, {5, 1}};
    EXPECT_EQ(prime_factorize(360), exp360);

    const std::vector<PrimeFactor> exp64 = {{2, 6}};
    EXPECT_EQ(prime_factorize(64), exp64);

    const std::vector<PrimeFactor> exp997 = {{997, 1}};
    EXPECT_EQ(prime_factorize(997), exp997);

    const std::vector<PrimeFactor> exp997sq = {{997, 2}};
    EXPECT_EQ(prime_factorize(std::uint64_t{997} * 997), exp997sq);
    EXPECT_FALSE(is_prime(std::uint64_t{997} * 997));
}

TEST(PrimeFactorizationTest, IntMaxAndUint64BoundariesDoNotOverflow) {
    // 2^31 - 1 = 2147483647 is prime; `d * d <= n` would overflow signed 32-bit int.
    constexpr std::uint64_t kIntMax = static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max());
    const std::vector<PrimeFactor> expected_int_max = {{kIntMax, 1}};
    EXPECT_EQ(prime_factorize(kIntMax), expected_int_max);
    EXPECT_TRUE(is_prime(kIntMax));
    EXPECT_FALSE(is_prime(kIntMax - 1));

    // Max power of two in uint64_t: 2^63.
    const std::vector<PrimeFactor> expected_pow2 = {{2, 63}};
    EXPECT_EQ(prime_factorize(std::uint64_t{1} << 63), expected_pow2);

    // 2^32 - 1 = 3 * 5 * 17 * 257 * 65537.
    constexpr std::uint64_t kUint32Max = std::numeric_limits<std::uint32_t>::max();
    const std::vector<PrimeFactor> expected_u32_max = {
        {3, 1}, {5, 1}, {17, 1}, {257, 1}, {65537, 1}};
    EXPECT_EQ(prime_factorize(kUint32Max), expected_u32_max);

    // 2^64 - 1 = (2^32 - 1) * (2^32 + 1) = 3 * 5 * 17 * 257 * 641 * 65537 * 6700417.
    constexpr std::uint64_t kUint64Max = std::numeric_limits<std::uint64_t>::max();
    const std::vector<PrimeFactor> expected_u64_max = {
        {3, 1}, {5, 1}, {17, 1}, {257, 1}, {641, 1}, {65537, 1}, {6700417, 1}};
    EXPECT_EQ(prime_factorize(kUint64Max), expected_u64_max);
    EXPECT_FALSE(is_prime(kUint64Max));
}

TEST(PrimeFactorizationTest, IsPrimeSmallWheelBoundaryCases) {
    EXPECT_FALSE(is_prime(0));
    EXPECT_FALSE(is_prime(1));
    EXPECT_TRUE(is_prime(2));
    EXPECT_TRUE(is_prime(3));
    EXPECT_FALSE(is_prime(4));
    EXPECT_TRUE(is_prime(5));
    EXPECT_FALSE(is_prime(9));
    EXPECT_FALSE(is_prime(25));
    EXPECT_FALSE(is_prime(49));
}

TEST(PrimeFactorizationTest, ProductReconstructsOriginalNumberAndRemainsSorted) {
    for (std::uint64_t n = 2; n <= 500; ++n) {
        const auto factors = prime_factorize(n);
        std::uint64_t prod = 1;
        std::uint64_t prev_prime = 0;
        for (const auto& f : factors) {
            EXPECT_GT(f.prime, prev_prime);
            EXPECT_TRUE(is_prime(f.prime));
            EXPECT_GE(f.exponent, 1u);
            for (std::uint32_t e = 0; e < f.exponent; ++e) {
                prod *= f.prime;
            }
            prev_prime = f.prime;
        }
        EXPECT_EQ(prod, n);
    }
}

} // namespace
} // namespace algo::numbers

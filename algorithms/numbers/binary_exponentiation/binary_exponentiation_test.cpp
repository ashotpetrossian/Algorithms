#include "binary_exponentiation.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace algo::numbers {
namespace {

static_assert(mul_mod(3, 5, 7) == 1);
static_assert(mul_mod(10, 20, 0) == 0);
static_assert(mul_mod(10, 20, 1) == 0);
static_assert(int_pow(3, 13) == 1'594'323);
static_assert(int_pow(0, 0) == 1);

TEST(BinaryExponentiationTest, BasicPowersAndEdgeExponents) {
    EXPECT_EQ(mod_pow(2, 0, 1'000'000'007), 1);
    EXPECT_EQ(mod_pow(0, 0, 1'000'000'007), 1);
    EXPECT_EQ(mod_pow(0, 15, 1'000'000'007), 0);
    EXPECT_EQ(mod_pow(3, 13, 100), 23);
    EXPECT_EQ(mod_pow(3, 13, 1'000'000'007), 1'594'323);
    EXPECT_EQ(mod_pow(2, 10, 1000), 24);
    EXPECT_EQ(int_pow(3, 13), 1'594'323);
    EXPECT_EQ(int_pow(-2, 5), -32);
}

TEST(BinaryExponentiationTest, ModulusOneAndNegativeBases) {
    EXPECT_EQ(mod_pow(5, 0, 1), 0);
    EXPECT_EQ(mod_pow(5, 10, 1), 0);
    EXPECT_EQ(mod_pow(-5, 0, 7), 1);
    EXPECT_EQ(mod_pow(-2, 3, 7), 6);   // -8 mod 7 == 6
    EXPECT_EQ(mod_pow(-2, 4, 7), 2);   // 16 mod 7 == 2
}

TEST(BinaryExponentiationTest, MulModEdgeCasesAndFullUint64Range) {
    EXPECT_EQ(mul_mod(123, 456, 0), 0ULL);
    EXPECT_EQ(mul_mod(123, 456, 1), 0ULL);
    EXPECT_EQ(mul_mod(0, 999, 17), 0ULL);
    EXPECT_EQ(mul_mod(999, 0, 17), 0ULL);

    constexpr std::uint64_t kMaxU64 = std::numeric_limits<std::uint64_t>::max();
    EXPECT_EQ(mul_mod(kMaxU64, kMaxU64, kMaxU64), 0ULL);
    EXPECT_EQ(mul_mod(kMaxU64 - 1ULL, kMaxU64 - 1ULL, kMaxU64), 1ULL);

    constexpr std::uint64_t kAboveInt64 = (std::uint64_t{1} << 63) + 29ULL;
    EXPECT_EQ(mul_mod(kAboveInt64 - 2ULL, kAboveInt64 - 3ULL, kAboveInt64), 6ULL);
}

TEST(BinaryExponentiationTest, IntPowEdgeAndBoundaryCases) {
    EXPECT_EQ(int_pow(0, 0), 1);
    EXPECT_EQ(int_pow(0, 1), 0);
    EXPECT_EQ(int_pow(0, 10), 0);
    EXPECT_EQ(int_pow(5, 0), 1);
    EXPECT_EQ(int_pow(1, 1'000'000ULL), 1);
    EXPECT_EQ(int_pow(-1, 0), 1);
    EXPECT_EQ(int_pow(-1, 1), -1);
    EXPECT_EQ(int_pow(-1, 999'999ULL), -1);
    EXPECT_EQ(int_pow(-1, 1'000'000ULL), 1);
    EXPECT_EQ(int_pow(-3, 2), 9);
    EXPECT_EQ(int_pow(2, 62), std::int64_t{1} << 62);
    EXPECT_EQ(int_pow(-2, 63), std::numeric_limits<std::int64_t>::min());
    EXPECT_EQ(int_pow(std::numeric_limits<std::int64_t>::min(), 0), 1);
    EXPECT_EQ(int_pow(std::numeric_limits<std::int64_t>::min(), 1),
              std::numeric_limits<std::int64_t>::min());
}

TEST(BinaryExponentiationTest, LargeInputsWithoutOverflow) {
    // Base > sqrt(INT64_MAX) previously overflowed before % mod.
    constexpr std::int64_t kLargeMod = 1'000'000'000'000'000'003LL; // > 10^18 prime
    EXPECT_EQ(mod_pow(kLargeMod - 1, 2, kLargeMod), 1);
    EXPECT_EQ(mod_pow(kLargeMod - 1, 3, kLargeMod), kLargeMod - 1);
    EXPECT_EQ(mod_pow(std::numeric_limits<std::int64_t>::max(), 2, 1'000'000'007),
              mod_pow(std::numeric_limits<std::int64_t>::max() % 1'000'000'007, 2, 1'000'000'007));

    constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();
    constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
    EXPECT_EQ(mod_pow(kMin, 0, 1), 0);
    EXPECT_EQ(mod_pow(kMin, 5, 1), 0);
    EXPECT_EQ(mod_pow(kMin, 0, kMax), 1);
    EXPECT_EQ(mod_pow(kMin, 1, kMax), kMax - 1);
    EXPECT_EQ(mod_pow(kMin, 2, kMax), 1);
    EXPECT_EQ(mod_pow(kMin, 3, kMax), kMax - 1);
    EXPECT_EQ(mod_pow(kMin, 1, 2), 0);
    EXPECT_EQ(mod_pow(kMax, 1, 2), 1);
    EXPECT_EQ(mod_pow(kMax, 2, kMax), 0);
    EXPECT_EQ(mod_pow(kMax - 1, 2, kMax), 1);
    EXPECT_EQ(mod_pow(1, kMax, 1'000'000'007), 1);
    EXPECT_EQ(mod_pow(0, kMax, 1'000'000'007), 0);
    EXPECT_EQ(mod_pow(-1, kMax, 1'000'000'007), 1'000'000'006);

    // Fermat's Little Theorem: 7^(p-1) == 1 (mod p)
    constexpr std::int64_t kPrime = 1'000'000'007;
    EXPECT_EQ(mod_pow(7, kPrime - 1, kPrime), 1);
}

TEST(BinaryExponentiationTest, ExponentLawsAndExhaustiveCrossCheck) {
    for (std::int64_t base = -5; base <= 5; ++base) {
        for (std::int64_t mod = 1; mod <= 13; ++mod) {
            std::int64_t naive = 1 % mod;
            const std::int64_t step = ((base % mod) + mod) % mod;
            for (std::int64_t exp = 0; exp <= 10; ++exp) {
                EXPECT_EQ(mod_pow(base, exp, mod), naive);
                naive = (naive * step) % mod;
            }
        }
    }

    constexpr std::array<std::int64_t, 4> kBases{-12345, -1, 7, 987654321};
    constexpr std::array<std::int64_t, 3> kMods{1, 97, 1'000'000'007};
    for (const std::int64_t a : kBases) {
        for (const std::int64_t m : kMods) {
            constexpr std::int64_t x = 19;
            constexpr std::int64_t y = 27;
            const auto lhs = mod_pow(a, x + y, m);
            const auto rhs = static_cast<std::int64_t>(mul_mod(
                static_cast<std::uint64_t>(mod_pow(a, x, m)),
                static_cast<std::uint64_t>(mod_pow(a, y, m)),
                static_cast<std::uint64_t>(m)));
            EXPECT_EQ(lhs, rhs);
            EXPECT_EQ(mod_pow(a, x * y, m), mod_pow(mod_pow(a, x, m), y, m));
        }
    }
}

TEST(BinaryExponentiationTest, RejectsInvalidArguments) {
    EXPECT_THROW((void)mod_pow(2, 5, 0), std::invalid_argument);
    EXPECT_THROW((void)mod_pow(2, 5, -7), std::invalid_argument);
    EXPECT_THROW((void)mod_pow(2, 5, std::numeric_limits<std::int64_t>::min()),
                 std::invalid_argument);
    EXPECT_THROW((void)mod_pow(2, -1, 7), std::invalid_argument);
    EXPECT_THROW((void)mod_pow(2, std::numeric_limits<std::int64_t>::min(), 7),
                 std::invalid_argument);
}

} // namespace
} // namespace algo::numbers

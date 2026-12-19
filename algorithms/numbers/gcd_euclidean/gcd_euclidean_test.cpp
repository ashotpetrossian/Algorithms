#include "gcd_euclidean.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>

namespace algo::numbers {
namespace {

static_assert(gcd(48, 18) == 6u);
static_assert(gcd(0, 0) == 0u);
static_assert(lcm(12, 18) == 36u);
static_assert(lcm(0, 15) == 0u);
static_assert(extended_gcd(48, 18) == ExtendedGcdResult{6, -1, 3});

TEST(GcdEuclideanTest, BasicZeroAndNegativeInputs) {
    EXPECT_EQ(gcd(48, 18), 6u);
    EXPECT_EQ(gcd(18, 48), 6u);
    EXPECT_EQ(gcd(17, 13), 1u);
    EXPECT_EQ(gcd(12, 12), 12u);
    EXPECT_EQ(gcd(-12, 12), 12u);
    EXPECT_EQ(gcd(-12, -12), 12u);
    EXPECT_EQ(gcd(1, 1), 1u);
    EXPECT_EQ(gcd(-1, -1), 1u);
    EXPECT_EQ(gcd(0, 0), 0u);
    EXPECT_EQ(gcd(0, 25), 25u);
    EXPECT_EQ(gcd(25, 0), 25u);
    EXPECT_EQ(gcd(0, -25), 25u);
    EXPECT_EQ(gcd(-25, 0), 25u);
    EXPECT_EQ(gcd(-48, 18), 6u);
    EXPECT_EQ(gcd(48, -18), 6u);
    EXPECT_EQ(gcd(-48, -18), 6u);

    // Consecutive Fibonacci numbers (worst-case Euclidean step count) are always coprime.
    std::int64_t f_prev = 1;
    std::int64_t f_curr = 1;
    for (int i = 2; i < 90; ++i) {
        const std::int64_t f_next = f_prev + f_curr;
        f_prev = f_curr;
        f_curr = f_next;
        EXPECT_EQ(gcd(f_curr, f_prev), 1u);
    }

    // Must handle INT64_MIN and INT64_MAX without signed overflow UB.
    constexpr auto kMin = std::numeric_limits<std::int64_t>::min();
    constexpr auto kMax = std::numeric_limits<std::int64_t>::max();
    constexpr auto kAbsMin = std::uint64_t{1} << 63;
    EXPECT_EQ(gcd(kMin, -1), 1u);
    EXPECT_EQ(gcd(kMin, 2), 2u);
    EXPECT_EQ(gcd(kMin, 0), kAbsMin);
    EXPECT_EQ(gcd(0, kMin), kAbsMin);
    EXPECT_EQ(gcd(kMin, kMin), kAbsMin);
    EXPECT_EQ(gcd(kMax, kMax), static_cast<std::uint64_t>(kMax));
    EXPECT_EQ(gcd(kMax, kMax - 1), 1u);
}

TEST(GcdEuclideanTest, LcmHandlesZeroBoundaryAndOverflow) {
    EXPECT_EQ(lcm(12, 18), 36u);
    EXPECT_EQ(lcm(48, 18), 144u);
    EXPECT_EQ(lcm(17, 13), 221u);
    EXPECT_EQ(lcm(-12, 18), 36u);
    EXPECT_EQ(lcm(12, -18), 36u);
    EXPECT_EQ(lcm(-12, -18), 36u);
    EXPECT_EQ(lcm(0, 0), 0u);
    EXPECT_EQ(lcm(0, 15), 0u);
    EXPECT_EQ(lcm(15, 0), 0u);

    constexpr auto kMin = std::numeric_limits<std::int64_t>::min();
    constexpr auto kMax = std::numeric_limits<std::int64_t>::max();
    constexpr auto kAbsMin = std::uint64_t{1} << 63;
    EXPECT_EQ(lcm(kMin, 0), 0u);
    EXPECT_EQ(lcm(0, kMin), 0u);
    EXPECT_EQ(lcm(kMin, 1), kAbsMin);
    EXPECT_EQ(lcm(kMin, 2), kAbsMin);
    EXPECT_EQ(lcm(std::int64_t{1} << 62, 2), std::uint64_t{1} << 62);
    EXPECT_EQ(lcm(kMax, 2), static_cast<std::uint64_t>(kMax) * std::uint64_t{2});

    EXPECT_THROW((void)lcm(1'000'000'000'003LL, 1'000'000'000'039LL), std::overflow_error);
    EXPECT_THROW((void)lcm(kMin, 3), std::overflow_error);
    EXPECT_THROW((void)lcm(kMax, 3), std::overflow_error);
}

TEST(GcdEuclideanTest, ExtendedGcdSatisfiesBezoutIdentityAndEdgeCases) {
    EXPECT_EQ(extended_gcd(48, 18), (ExtendedGcdResult{6, -1, 3}));
    EXPECT_EQ(extended_gcd(-48, 18), (ExtendedGcdResult{6, 1, 3}));
    EXPECT_EQ(extended_gcd(48, -18), (ExtendedGcdResult{6, -1, -3}));
    EXPECT_EQ(extended_gcd(-48, -18), (ExtendedGcdResult{6, 1, -3}));
    EXPECT_EQ(extended_gcd(-5, 2), (ExtendedGcdResult{1, -1, -2}));
    EXPECT_EQ(extended_gcd(0, 0), (ExtendedGcdResult{0, 1, 0}));

    constexpr auto kMin = std::numeric_limits<std::int64_t>::min();
    constexpr auto kMax = std::numeric_limits<std::int64_t>::max();
    const std::pair<std::int64_t, std::int64_t> pairs[] = {
        {48, 18},   {35, 15},    {17, 13},   {-17, 13},  {17, -13}, {-48, 18},
        {48, -18},  {-48, -18},  {-5, 2},    {0, 0},     {0, 9},    {9, 0},
        {0, -9},    {-9, 0},     {1, 1},     {-1, -1},   {12, 12},  {-12, 12},
        {6765, 4181}, {kMax, 1}, {kMax, 2},  {kMax, kMax - 1}, {-kMax, kMax - 1},
    };
    for (auto [a, b] : pairs) {
        const auto res = extended_gcd(a, b);
        EXPECT_GE(res.g, 0);
        EXPECT_EQ(static_cast<std::uint64_t>(res.g), gcd(a, b));
        EXPECT_EQ(a * res.x + b * res.y, res.g);
        if (res.g > 0) {
            EXPECT_EQ(a % res.g, 0);
            EXPECT_EQ(b % res.g, 0);
        }
    }

    // Verify modular multiplicative inverse invariant when gcd(a, m) == 1.
    constexpr std::int64_t m = 1'000'000'007LL;
    for (std::int64_t a : {3LL, 17LL, 123456789LL, -42LL}) {
        const auto res = extended_gcd(a, m);
        ASSERT_EQ(res.g, 1);
        const std::int64_t a_mod = ((a % m) + m) % m;
        const std::int64_t inv = ((res.x % m) + m) % m;
        EXPECT_EQ((a_mod * inv) % m, 1);
    }

    EXPECT_THROW((void)extended_gcd(kMin, 0), std::invalid_argument);
    EXPECT_THROW((void)extended_gcd(0, kMin), std::invalid_argument);
    EXPECT_THROW((void)extended_gcd(kMin, 1), std::invalid_argument);
    EXPECT_THROW((void)extended_gcd(kMin, -1), std::invalid_argument);
    EXPECT_THROW((void)extended_gcd(kMin, kMin), std::invalid_argument);
}

} // namespace
} // namespace algo::numbers

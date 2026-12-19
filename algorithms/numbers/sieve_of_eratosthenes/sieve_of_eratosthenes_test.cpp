#include "sieve_of_eratosthenes.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

namespace algo::numbers {
namespace {

bool is_prime_trial(std::size_t n) {
    if (n < 2) {
        return false;
    }
    if (n == 2) {
        return true;
    }
    if (n % 2 == 0) {
        return false;
    }
    for (std::size_t d = 3; d <= n / d; d += 2) {
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

TEST(SieveOfEratosthenesTest, HandlesSmallAndBoundaryLimits) {
    EXPECT_TRUE(primes_up_to(0).empty());
    EXPECT_TRUE(primes_up_to(1).empty());

    EXPECT_EQ(sieve_is_prime(0), (std::vector<bool>{false}));
    EXPECT_EQ(sieve_is_prime(1), (std::vector<bool>{false, false}));
    EXPECT_EQ(sieve_is_prime(2), (std::vector<bool>{false, false, true}));
    EXPECT_EQ(sieve_is_prime(3), (std::vector<bool>{false, false, true, true}));
    EXPECT_EQ(sieve_is_prime(4), (std::vector<bool>{false, false, true, true, false}));

    const std::vector<std::size_t> exp2 = {2};
    EXPECT_EQ(primes_up_to(2), exp2);

    const std::vector<std::size_t> exp30 = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};
    EXPECT_EQ(primes_up_to(29), exp30);
    EXPECT_EQ(primes_up_to(30), exp30);

    EXPECT_THROW((void)sieve_is_prime(std::numeric_limits<std::size_t>::max()), std::overflow_error);
    EXPECT_THROW((void)primes_up_to(std::numeric_limits<std::size_t>::max()), std::overflow_error);
}

TEST(SieveOfEratosthenesTest, MarksPrimeSquaresAtExactSqrtBoundary) {
    for (const std::size_t p : {std::size_t{2}, std::size_t{3}, std::size_t{5},
                                std::size_t{7}, std::size_t{11}, std::size_t{13}}) {
        const std::size_t sq = p * p;
        const auto table = sieve_is_prime(sq);
        ASSERT_EQ(table.size(), sq + 1);
        EXPECT_TRUE(table[p]);
        EXPECT_FALSE(table[sq]);
        EXPECT_EQ(primes_up_to(sq), primes_up_to(sq - 1));
    }
    const auto tbl27 = sieve_is_prime(27);
    EXPECT_FALSE(tbl27[27]);
}

TEST(SieveOfEratosthenesTest, MatchesTrialDivisionAndTableConsistency) {
    constexpr std::size_t kLimit = 2000;
    const auto table = sieve_is_prime(kLimit);
    const auto primes = primes_up_to(kLimit);

    ASSERT_EQ(table.size(), kLimit + 1);
    std::vector<std::size_t> expected;
    for (std::size_t x = 0; x <= kLimit; ++x) {
        const bool trial = is_prime_trial(x);
        EXPECT_EQ(table[x], trial) << "mismatch at x=" << x;
        if (trial) {
            expected.push_back(x);
        }
    }
    EXPECT_EQ(primes, expected);
    for (std::size_t idx = 1; idx < primes.size(); ++idx) {
        EXPECT_LT(primes[idx - 1], primes[idx]);
    }
}

TEST(SieveOfEratosthenesTest, ExactPrimeCountsUpToTenThousand) {
    // Known values of pi(n): pi(100)=25, pi(1000)=168, pi(10000)=1229.
    EXPECT_EQ(primes_up_to(100).size(), 25u);
    EXPECT_EQ(primes_up_to(1000).size(), 168u);
    EXPECT_EQ(primes_up_to(10'000).size(), 1229u);
}

} // namespace
} // namespace algo::numbers

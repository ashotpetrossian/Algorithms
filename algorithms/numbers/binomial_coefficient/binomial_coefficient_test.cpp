#include "binomial_coefficient.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <stdexcept>

namespace algo::numbers {
namespace {

TEST(BinomialCoefficientTest, BasicValuesAndSymmetry) {
    EXPECT_EQ(binomial(0, 0), 1u);
    EXPECT_EQ(binomial(1, 0), 1u);
    EXPECT_EQ(binomial(1, 1), 1u);
    EXPECT_EQ(binomial(5, 0), 1u);
    EXPECT_EQ(binomial(5, 5), 1u);
    EXPECT_EQ(binomial(5, 2), 10u);
    EXPECT_EQ(binomial(5, 3), 10u);
    EXPECT_EQ(binomial(10, 4), 210u);
    EXPECT_EQ(binomial(10, 6), 210u);
    EXPECT_EQ(binomial(20, 10), 184'756u);
}

TEST(BinomialCoefficientTest, OutOfRangeKReturnsZeroAndNegativeNThrows) {
    EXPECT_EQ(binomial(5, 6), 0u);
    EXPECT_EQ(binomial(5, -1), 0u);
    EXPECT_EQ(binomial(0, 1), 0u);
    EXPECT_EQ(binomial(0, -1), 0u);
    EXPECT_THROW((void)binomial(-1, 0), std::invalid_argument);
    EXPECT_THROW((void)binomial(-1, -1), std::invalid_argument);
    EXPECT_THROW((void)binomial(std::numeric_limits<std::int64_t>::min(), 0), std::invalid_argument);
}

TEST(BinomialCoefficientTest, PascalsIdentitySymmetryAndRowSums) {
    for (std::int64_t n = 0; n <= 20; ++n) {
        std::uint64_t row_sum = 0;
        for (std::int64_t k = 0; k <= n; ++k) {
            const std::uint64_t val = binomial(n, k);
            EXPECT_EQ(val, binomial(n, n - k));
            if (k > 0 && k < n) {
                EXPECT_EQ(val, binomial(n - 1, k - 1) + binomial(n - 1, k));
            }
            row_sum += val;
        }
        EXPECT_EQ(row_sum, 1ULL << static_cast<unsigned>(n));
    }
}

TEST(BinomialCoefficientTest, AvoidsIntermediateOverflowOnLargeExactResults) {
    // C(62, 31) and C(66, 33) fit in uint64_t, whereas multiplying before dividing overflows.
    EXPECT_EQ(binomial(62, 31), 465'428'353'255'261'088ULL);
    EXPECT_EQ(binomial(66, 33), 7'219'428'434'016'265'740ULL);
    EXPECT_EQ(binomial(67, 33), 14'226'520'737'620'288'370ULL);
    EXPECT_EQ(binomial(6'074'001'000LL, 2), 18'446'744'070'963'499'500ULL);

    // Exact overflow thresholds must throw std::overflow_error rather than silently wrap.
    EXPECT_THROW((void)binomial(68, 34), std::overflow_error);
    EXPECT_THROW((void)binomial(70, 35), std::overflow_error);
    EXPECT_THROW((void)binomial(6'074'001'001LL, 2), std::overflow_error);

    constexpr std::int64_t kMaxN = std::numeric_limits<std::int64_t>::max();
    EXPECT_EQ(binomial(kMaxN, 0), 1ULL);
    EXPECT_EQ(binomial(kMaxN, kMaxN), 1ULL);
    EXPECT_EQ(binomial(kMaxN, 1), static_cast<std::uint64_t>(kMaxN));
    EXPECT_EQ(binomial(kMaxN, kMaxN - 1), static_cast<std::uint64_t>(kMaxN));
    EXPECT_THROW((void)binomial(kMaxN, 2), std::overflow_error);
    EXPECT_THROW((void)binomial(kMaxN, kMaxN - 2), std::overflow_error);
}

} // namespace
} // namespace algo::numbers

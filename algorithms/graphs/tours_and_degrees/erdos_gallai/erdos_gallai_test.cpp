#include "algorithms/graphs/tours_and_degrees/erdos_gallai/erdos_gallai.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <gtest/gtest.h>
#include <limits>
#include <vector>

namespace {

using algo::graph::is_graphical_sequence;

// Independent Havel-Hakimi oracle used to exhaustively cross-check Erdos-Gallai on small sequences.
bool havel_hakimi_oracle(std::vector<int> deg) {
    while (true) {
        std::sort(deg.begin(), deg.end(), std::greater<int>{});
        while (!deg.empty() && deg.back() == 0) {
            deg.pop_back();
        }
        if (deg.empty()) {
            return true;
        }
        const int d = deg.front();
        deg.erase(deg.begin());
        if (d < 0 || static_cast<std::size_t>(d) > deg.size()) {
            return false;
        }
        for (int i = 0; i < d; ++i) {
            --deg[static_cast<std::size_t>(i)];
            if (deg[static_cast<std::size_t>(i)] < 0) {
                return false;
            }
        }
    }
}

TEST(ErdosGallai, ValidGraphicalSequences) {
    EXPECT_TRUE(is_graphical_sequence(std::vector<int>{}));
    EXPECT_TRUE(is_graphical_sequence(std::vector<int>{0}));
    EXPECT_TRUE(is_graphical_sequence(std::vector<int>{0, 0, 0, 0}));
    EXPECT_TRUE(is_graphical_sequence(std::vector<int>{1, 1}));             // K_2
    EXPECT_TRUE(is_graphical_sequence(std::vector<int>{2, 2, 2}));          // C_3
    EXPECT_TRUE(is_graphical_sequence(std::vector<int>{3, 3, 2, 2}));       // K_4 minus 1 edge
    EXPECT_TRUE(is_graphical_sequence(std::vector<int>{4, 3, 3, 2, 2, 2})); // Unsorted valid
    EXPECT_TRUE(is_graphical_sequence(std::vector<int>{2, 4, 2, 3, 2, 3})); // Unsorted permutation
    EXPECT_TRUE(is_graphical_sequence(std::vector<int>{5, 5, 3, 3, 2, 2})); // Two universal vertices + edge
    EXPECT_TRUE(is_graphical_sequence(std::vector<int>{4, 1, 1, 1, 1}));    // Star K_{1,4}
    EXPECT_TRUE(is_graphical_sequence(std::vector<int>{3, 3, 3, 3, 0, 0})); // Disconnected K_4 + 2 K_1
    EXPECT_TRUE(is_graphical_sequence(std::array<int, 4>{3, 3, 2, 2}));     // Fixed-size array via std::span
}

TEST(ErdosGallai, RejectsNegativeAndOutOfBoundsDegrees) {
    // Regression: legacy implementation accepted negative degrees like {-2, -2}.
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{-2, -2}));
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{2, 2, -2, 0}));
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{-1, 1}));
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{3, 1, 1})); // d >= n
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{1}));       // d == n
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{std::numeric_limits<int>::min(), 0}));
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{2, 2, std::numeric_limits<int>::max()}));
}

TEST(ErdosGallai, RejectsOddSumAndGenuineInequalityFailures) {
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{2, 1, 0}));          // Odd sum
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{3, 3, 3, 1}));       // Even sum=10, fails k=2
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{1, 3, 3, 3}));       // Unsorted invalid
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{3, 3, 1, 1}));       // Even sum=8, fails k=2
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{4, 4, 4, 2, 0}));    // Even sum=14, fails k=1
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{4, 4, 4, 4, 1, 1})); // Passes k=1,2; fails k=3
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{5, 5, 5, 5, 3, 3})); // Passes k=1..3; fails k=4
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{3, 5, 5, 5, 5, 3})); // Unsorted k=4 failure
    EXPECT_FALSE(is_graphical_sequence(std::vector<int>{5, 5, 3, 2, 2, 1})); // Even sum=18, fails k=2
}

TEST(ErdosGallai, DoesNotMutateCallerInput) {
    const std::vector<int> original = {1, 3, 2, 2, 2};
    std::vector<int> copy = original;
    EXPECT_TRUE(is_graphical_sequence(copy));
    EXPECT_EQ(copy, original);
}

TEST(ErdosGallai, ExhaustiveAgreementWithHavelHakimiUpToN6) {
    // Exhaustively test every non-increasing sequence of length n in [1..6] with degrees in [0..n-1].
    for (int n = 1; n <= 6; ++n) {
        std::vector<int> seq(static_cast<std::size_t>(n), 0);
        auto dfs = [&](auto& self, int idx, int max_val) -> void {
            if (idx == n) {
                const bool expected = havel_hakimi_oracle(seq);
                EXPECT_EQ(is_graphical_sequence(seq), expected);
                std::vector<int> reversed(seq.rbegin(), seq.rend());
                EXPECT_EQ(is_graphical_sequence(reversed), expected);
                return;
            }
            for (int v = 0; v <= max_val; ++v) {
                seq[static_cast<std::size_t>(idx)] = v;
                self(self, idx + 1, v);
            }
        };
        dfs(dfs, 0, n - 1);
    }
}

TEST(ErdosGallai, LargeCompleteGraphNoOverflow) {
    const int n = 50000;
    std::vector<int> complete(static_cast<std::size_t>(n), n - 1);
    EXPECT_TRUE(is_graphical_sequence(complete));

    std::vector<int> star(static_cast<std::size_t>(n), 1);
    star[0] = n - 1;
    EXPECT_TRUE(is_graphical_sequence(star));

    std::vector<int> invalid_double_star(static_cast<std::size_t>(n), 1);
    invalid_double_star[0] = n - 1;
    invalid_double_star[1] = n - 1;
    EXPECT_FALSE(is_graphical_sequence(invalid_double_star));
}

} // namespace

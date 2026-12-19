#include "largest_suffix.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <string_view>

namespace algo::strings {
namespace {

using std::string_view_literals::operator""sv;

static_assert(largest_suffix_index("") == 0);
static_assert(largest_suffix("") == "");
static_assert(largest_suffix_index("a") == 0);
static_assert(largest_suffix_index("cacacb") == 4);
static_assert(largest_suffix("cacacb") == "cb");
static_assert(largest_suffix_index("leetcode") == 3);
static_assert(largest_suffix("leetcode") == "tcode");

std::size_t brute_force_largest_suffix_index(std::string_view s) {
    std::size_t best = 0;
    for (std::size_t idx = 1; idx < s.size(); ++idx) {
        if (s.substr(idx) > s.substr(best)) {
            best = idx;
        }
    }
    return best;
}

void verify_all_strings(std::size_t max_len, char max_char) {
    for (std::size_t len = 0; len <= max_len; ++len) {
        std::string cur(len, 'a');
        while (true) {
            const std::size_t expected = brute_force_largest_suffix_index(cur);
            const std::size_t actual = largest_suffix_index(cur);
            ASSERT_EQ(actual, expected) << "Index mismatch on: " << cur;
            ASSERT_EQ(largest_suffix(cur), std::string_view(cur).substr(expected));

            std::size_t pos = len;
            while (pos > 0 && cur[pos - 1] == max_char) {
                cur[pos - 1] = 'a';
                --pos;
            }
            if (pos == 0) {
                break;
            }
            ++cur[pos - 1];
        }
    }
}

TEST(LargestSuffixTest, HandlesEmptySinglePeriodicAndJumpCases) {
    EXPECT_EQ(largest_suffix_index(""), 0U);
    EXPECT_EQ(largest_suffix(""), "");
    EXPECT_EQ(largest_suffix_index("a"), 0U);
    EXPECT_EQ(largest_suffix("a"), "a");
    EXPECT_EQ(largest_suffix("abab"), "bab");
    EXPECT_EQ(largest_suffix_index("leetcode"), 3U);
    EXPECT_EQ(largest_suffix("leetcode"), "tcode");
    EXPECT_EQ(largest_suffix_index("cacacb"), 4U);
    EXPECT_EQ(largest_suffix("cacacb"), "cb");
    EXPECT_EQ(largest_suffix_index("baac"), 3U);
    EXPECT_EQ(largest_suffix("baac"), "c");
    EXPECT_EQ(largest_suffix_index("caca"), 0U);
    EXPECT_EQ(largest_suffix("caca"), "caca");
    EXPECT_EQ(largest_suffix_index("zzzzzz"), 0U);
    EXPECT_EQ(largest_suffix("zzzzzz"), "zzzzzz");
}

TEST(LargestSuffixTest, MatchesBruteForceWithBinaryAndNonAsciiBytes) {
    const std::string_view samples[] = {
        "banana"sv,
        "mississippi"sv,
        "abacabadabacaba"sv,
        "zyxwvutsrqponmlkjihgfedcba"sv,
        "aabbaabbaac"sv,
        "cabababab"sv,
        "ababcb"sv,
        "\x7f\x80\x01\xff\x80"sv,
        "a\0b\0c\0a"sv,
        "\x00\xff\xfe\xff"sv,
    };
    for (const std::string_view s : samples) {
        const std::size_t expected = brute_force_largest_suffix_index(s);
        EXPECT_EQ(largest_suffix_index(s), expected);
        const std::string_view view = largest_suffix(s);
        EXPECT_EQ(view, s.substr(expected));
        if (!s.empty()) {
            EXPECT_EQ(static_cast<const void*>(view.data()),
                      static_cast<const void*>(s.data() + expected));
        }
    }
}

TEST(LargestSuffixTest, MatchesBruteForceExhaustivelyOverSmallAlphabets) {
    verify_all_strings(6, 'c');
    verify_all_strings(10, 'b');
}

TEST(LargestSuffixTest, HandlesLargeRepetitiveStrings) {
    const std::string trailing_peak = std::string(10000, 'a') + 'b';
    EXPECT_EQ(largest_suffix_index(trailing_peak), 10000U);
    EXPECT_EQ(largest_suffix(trailing_peak), "b");

    const std::string leading_peak = 'b' + std::string(10000, 'a');
    EXPECT_EQ(largest_suffix_index(leading_peak), 0U);
    EXPECT_EQ(largest_suffix(leading_peak), leading_peak);

    std::string alternating;
    alternating.reserve(10000);
    for (std::size_t i = 0; i < 5000; ++i) {
        alternating += "ab";
    }
    EXPECT_EQ(largest_suffix_index(alternating), 1U);
    EXPECT_EQ(largest_suffix(alternating), std::string_view(alternating).substr(1));

    const std::string all_equal(10000, 'z');
    EXPECT_EQ(largest_suffix_index(all_equal), 0U);
}

} // namespace
} // namespace algo::strings

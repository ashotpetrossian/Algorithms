#include "z_algorithm.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <string_view>
#include <vector>

namespace algo::strings {
namespace {

std::vector<std::size_t> naive_z(std::string_view s) {
    const std::size_t n = s.size();
    std::vector<std::size_t> z(n, 0);
    for (std::size_t i = 1; i < n; ++i) {
        std::size_t k = 0;
        while (i + k < n && s[k] == s[i + k]) {
            ++k;
        }
        z[i] = k;
    }
    return z;
}

std::vector<std::size_t> naive_search(std::string_view text, std::string_view pattern) {
    std::vector<std::size_t> matches;
    if (pattern.empty() || pattern.size() > text.size()) {
        return matches;
    }
    for (std::size_t i = 0; i <= text.size() - pattern.size(); ++i) {
        if (text.substr(i, pattern.size()) == pattern) {
            matches.push_back(i);
        }
    }
    return matches;
}

TEST(ZAlgorithmTest, ComputesZArrayCorrectly) {
    EXPECT_TRUE(compute_z("").empty());
    EXPECT_EQ(compute_z("a"), (std::vector<std::size_t>{0}));
    EXPECT_EQ(compute_z("ab"), (std::vector<std::size_t>{0, 0}));
    EXPECT_EQ(compute_z("aa"), (std::vector<std::size_t>{0, 1}));
    EXPECT_EQ(compute_z("aabcaabxaaaz"),
              (std::vector<std::size_t>{0, 1, 0, 0, 3, 1, 0, 0, 2, 2, 1, 0}));
    EXPECT_EQ(compute_z("aabxaabxcaabxaabx"),
              (std::vector<std::size_t>{0, 1, 0, 0, 4, 1, 0, 0, 0, 8, 1, 0, 0, 4, 1, 0, 0}));
    EXPECT_EQ(compute_z("aaaaa"), (std::vector<std::size_t>{0, 4, 3, 2, 1}));
    EXPECT_EQ(compute_z(std::string_view("a\0a\0a", 5)),
              (std::vector<std::size_t>{0, 0, 3, 0, 1}));
}

TEST(ZAlgorithmTest, DelimiterFreeSearchHandlesSpecialCharsAndEdgeCases) {
    EXPECT_TRUE(z_search("abc", "").empty());
    EXPECT_TRUE(z_search("", "a").empty());
    EXPECT_TRUE(z_search("", "").empty());
    EXPECT_TRUE(z_search("ab", "abc").empty());
    EXPECT_TRUE(z_search("abcdef", "xyz").empty());

    EXPECT_EQ(z_search("a", "a"), (std::vector<std::size_t>{0}));
    EXPECT_TRUE(z_search("a", "b").empty());
    EXPECT_EQ(z_search("abcdef", "abcdef"), (std::vector<std::size_t>{0}));
    EXPECT_EQ(z_search("ababcabcabababd", "ababd"), (std::vector<std::size_t>{10}));
    EXPECT_EQ(z_search("aaaaa", "aa"), (std::vector<std::size_t>{0, 1, 2, 3}));

    // Regression: sentinel-based implementations fail when text or pattern contains '$'.
    EXPECT_EQ(z_search("price$10$10$20", "$10"), (std::vector<std::size_t>{5, 8}));
    EXPECT_EQ(z_search("$$$", "$$"), (std::vector<std::size_t>{0, 1}));

    // Embedded NUL bytes and arbitrary high bytes are handled safely without sentinels.
    EXPECT_EQ(z_search(std::string_view("a\0b\0a\0b", 7), std::string_view("a\0b", 3)),
              (std::vector<std::size_t>{0, 4}));
    EXPECT_EQ(z_search(std::string_view("\xff\x00\xff\xff\x00\xff", 6),
                       std::string_view("\xff\x00\xff", 3)),
              (std::vector<std::size_t>{0, 3}));
}

TEST(ZAlgorithmTest, MatchesNaiveReferenceAndZInvariants) {
    const std::array<std::string_view, 9> corpus{
        "",
        "x",
        "abacaba",
        "abaababaabaab",
        "aabcaabxaaaz",
        "aabxaabxcaabxaabx",
        "ababacababab",
        "$$$#$$$#$$$",
        std::string_view("a\0b\0a\0b\0a", 9),
    };

    for (std::string_view s : corpus) {
        const auto z = compute_z(s);
        ASSERT_EQ(z, naive_z(s));
        for (std::size_t i = 1; i < s.size(); ++i) {
            EXPECT_EQ(s.substr(0, z[i]), s.substr(i, z[i]));
            if (i + z[i] < s.size()) {
                EXPECT_NE(s[z[i]], s[i + z[i]]);
            }
        }
    }

    const std::array<std::string_view, 7> patterns{
        "", "a", "aa", "aba", "aabx", "$$", std::string_view("a\0b", 3),
    };
    for (std::string_view text : corpus) {
        for (std::string_view pat : patterns) {
            EXPECT_EQ(z_search(text, pat), naive_search(text, pat));
        }
    }
}

} // namespace
} // namespace algo::strings

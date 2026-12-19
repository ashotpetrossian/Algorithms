#include "kmp.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algo::strings {
namespace {

std::vector<std::size_t> naive_search(std::string_view text, std::string_view pattern) {
    std::vector<std::size_t> out;
    if (pattern.empty() || pattern.size() > text.size()) {
        return out;
    }
    for (std::size_t pos = 0; pos + pattern.size() <= text.size(); ++pos) {
        if (text.substr(pos, pattern.size()) == pattern) {
            out.push_back(pos);
        }
    }
    return out;
}

std::vector<std::string> all_binary_strings(std::size_t max_len) {
    std::vector<std::string> res = {""};
    for (std::size_t len = 1; len <= max_len; ++len) {
        const std::size_t count = std::size_t{1} << len;
        for (std::size_t mask = 0; mask < count; ++mask) {
            std::string s(len, 'a');
            for (std::size_t b = 0; b < len; ++b) {
                if (((mask >> b) & std::size_t{1}) != 0) {
                    s[b] = 'b';
                }
            }
            res.push_back(std::move(s));
        }
    }
    return res;
}

TEST(KmpTest, ComputesPrefixFunctionAccurately) {
    EXPECT_TRUE(compute_lps("").empty());
    EXPECT_EQ(compute_lps("a"), (std::vector<std::size_t>{0}));
    EXPECT_EQ(compute_lps("aaaa"), (std::vector<std::size_t>{0, 1, 2, 3}));
    EXPECT_EQ(compute_lps("abcd"), (std::vector<std::size_t>{0, 0, 0, 0}));
    EXPECT_EQ(compute_lps("ababd"), (std::vector<std::size_t>{0, 0, 1, 2, 0}));
    EXPECT_EQ(compute_lps("ababcabab"), (std::vector<std::size_t>{0, 0, 1, 2, 0, 1, 2, 3, 4}));
    EXPECT_EQ(compute_lps("aabaaab"), (std::vector<std::size_t>{0, 1, 0, 1, 2, 2, 3}));

    const std::string with_nul("a\0a\0a", 5);
    EXPECT_EQ(compute_lps(with_nul), (std::vector<std::size_t>{0, 0, 1, 2, 3}));
}

TEST(KmpTest, FindsExactOverlappingAndEdgeMatches) {
    EXPECT_EQ(kmp_search("ababababd", "ababd"), (std::vector<std::size_t>{4}));
    EXPECT_EQ(kmp_search("ababcabcabababd", "ababd"), (std::vector<std::size_t>{10}));
    EXPECT_EQ(kmp_search("aaaaa", "aa"), (std::vector<std::size_t>{0, 1, 2, 3}));
    EXPECT_EQ(kmp_search("abababa", "aba"), (std::vector<std::size_t>{0, 2, 4}));
    EXPECT_EQ(kmp_search("abacada", "a"), (std::vector<std::size_t>{0, 2, 4, 6}));
    EXPECT_EQ(kmp_search("ababd", "ababd"), (std::vector<std::size_t>{0}));
    EXPECT_EQ(kmp_search("a", "a"), (std::vector<std::size_t>{0}));

    EXPECT_TRUE(kmp_search("", "").empty());
    EXPECT_TRUE(kmp_search("", "a").empty());
    EXPECT_TRUE(kmp_search("abc", "").empty());
    EXPECT_TRUE(kmp_search("abcdef", "xyz").empty());
    EXPECT_TRUE(kmp_search("abc", "abcdef").empty());

    // Embedded NUL bytes must be handled purely by length without early termination or OOB reads.
    const std::string with_nul("a\0b\0a\0b", 7);
    EXPECT_TRUE(kmp_search(with_nul, "").empty());
    EXPECT_EQ(kmp_search(with_nul, std::string_view("\0b", 2)), (std::vector<std::size_t>{1, 5}));
    EXPECT_EQ(kmp_search(with_nul, std::string_view("a\0b", 3)), (std::vector<std::size_t>{0, 4}));
}

TEST(KmpTest, SatisfiesLpsInvariantsAndMatchesNaiveOracleExhaustively) {
    const std::vector<std::string> strings = all_binary_strings(5);

    for (const std::string& p : strings) {
        const std::vector<std::size_t> lps = compute_lps(p);
        ASSERT_EQ(lps.size(), p.size());
        const std::string_view pv(p);
        for (std::size_t i = 0; i < p.size(); ++i) {
            EXPECT_LE(lps[i], i);
            EXPECT_EQ(pv.substr(0, lps[i]), pv.substr(i + 1 - lps[i], lps[i]));
            for (std::size_t len = lps[i] + 1; len <= i; ++len) {
                EXPECT_NE(pv.substr(0, len), pv.substr(i + 1 - len, len));
            }
        }
    }

    for (const std::string& t : strings) {
        for (const std::string& p : strings) {
            EXPECT_EQ(kmp_search(t, p), naive_search(t, p));
        }
    }
}

} // namespace
} // namespace algo::strings

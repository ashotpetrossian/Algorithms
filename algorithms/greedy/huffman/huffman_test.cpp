#include "huffman.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

namespace algo::greedy {
namespace {

TEST(HuffmanTest, EmptyAndSingleUniqueSymbolRoundTrip) {
    HuffmanCodec empty_codec("");
    EXPECT_TRUE(empty_codec.empty());
    EXPECT_TRUE(empty_codec.code_table().empty());
    EXPECT_EQ(empty_codec.encode(""), "");
    EXPECT_EQ(empty_codec.decode(""), "");
    EXPECT_THROW((void)empty_codec.encode("a"), std::invalid_argument);
    EXPECT_THROW((void)empty_codec.decode("0"), std::invalid_argument);

    // Regression: single-symbol string previously lost all data!
    HuffmanCodec single("aaaaa");
    EXPECT_FALSE(single.empty());
    const auto single_tbl = single.code_table();
    ASSERT_EQ(single_tbl.size(), 1u);
    EXPECT_EQ(single_tbl.at('a'), "0");
    EXPECT_EQ(single.encode(""), "");
    EXPECT_EQ(single.decode(""), "");

    const std::string bits = single.encode("aaaaa");
    EXPECT_EQ(bits, "00000");
    EXPECT_EQ(single.decode(bits), "aaaaa");
    EXPECT_THROW((void)single.decode("1"), std::invalid_argument);
    EXPECT_THROW((void)single.decode("01"), std::invalid_argument);
}

TEST(HuffmanTest, TwoSymbolAndGeneralTextNeverDropFinalCharacter) {
    // Regression: old decode loop `index < n - 2` dropped the final 1-bit character in "ab"!
    HuffmanCodec two("ab");
    const std::string ab_bits = two.encode("ab");
    EXPECT_EQ(ab_bits.size(), 2u);
    EXPECT_EQ(two.decode(ab_bits), "ab");
    // Re-calling encode/decode must be stateless (never append previous output).
    EXPECT_EQ(two.decode(two.encode("bababa")), "bababa");

    HuffmanCodec trained("aaabbc");
    EXPECT_EQ(trained.decode(trained.encode("cab")), "cab");
    EXPECT_EQ(trained.encode(""), "");
    EXPECT_EQ(trained.decode(""), "");

    const std::string text = "this is an example for huffman encoding with repeated eeeeee!";
    HuffmanCodec codec(text);
    const std::string encoded = codec.encode(text);
    EXPECT_EQ(codec.decode(encoded), text);
    // Compressed bit length must beat fixed 8-bit ASCII significantly.
    EXPECT_LT(encoded.size(), text.size() * 8);
}

TEST(HuffmanTest, CodesAreStrictlyPrefixFreeAndOptimal) {
    // Classic frequency distribution: a:45, b:13, c:12, d:16, e:9, f:5 (CLRS example -> 224 bits total)
    const std::unordered_map<char, std::size_t> freqs{
        {'a', 45}, {'b', 13}, {'c', 12}, {'d', 16}, {'e', 9}, {'f', 5}
    };
    const std::string clrs =
        std::string(45, 'a') + std::string(13, 'b') + std::string(12, 'c') +
        std::string(16, 'd') + std::string(9, 'e') + std::string(5, 'f');
    HuffmanCodec codec(clrs);
    const auto tbl = codec.code_table();
    ASSERT_EQ(tbl.size(), freqs.size());

    // Verify prefix-free property, binary alphabet, and frequency-length monotonicity.
    for (const auto& [c1, s1] : tbl) {
        ASSERT_FALSE(s1.empty());
        for (char bit : s1) {
            EXPECT_TRUE(bit == '0' || bit == '1');
        }
        for (const auto& [c2, s2] : tbl) {
            if (c1 != c2) {
                EXPECT_FALSE(s2.starts_with(s1)) << s1 << " is a prefix of " << s2;
                if (freqs.at(c1) > freqs.at(c2)) {
                    EXPECT_LE(s1.size(), s2.size());
                }
            }
        }
    }
    EXPECT_EQ(codec.encode(clrs).size(), 224u);
    EXPECT_EQ(codec.decode(codec.encode(clrs)), clrs);

    // Fibonacci frequencies maximize tree depth for a given symbol count: depths 1..8.
    const std::string fib =
        std::string(1, 'a') + std::string(1, 'b') + std::string(2, 'c') +
        std::string(3, 'd') + std::string(5, 'e') + std::string(8, 'f') +
        std::string(13, 'g') + std::string(21, 'h') + std::string(34, 'i');
    HuffmanCodec fib_codec(fib);
    const auto fib_tbl = fib_codec.code_table();
    EXPECT_EQ(fib_tbl.at('i').size(), 1u);
    EXPECT_EQ(fib_tbl.at('a').size(), 8u);
    EXPECT_EQ(fib_tbl.at('b').size(), 8u);
    EXPECT_EQ(fib_codec.decode(fib_codec.encode(fib)), fib);
}

TEST(HuffmanTest, BinaryAll256BytesAndMoveSemantics) {
    std::string binary;
    std::array<std::size_t, 256> counts{};
    for (std::size_t b = 0; b < 256; ++b) {
        counts[b] = (b % 7) + 1;
        binary.append(counts[b], static_cast<char>(b));
    }

    HuffmanCodec original(binary);
    const auto tbl = original.code_table();
    ASSERT_EQ(tbl.size(), 256u);

    for (const auto& [c1, s1] : tbl) {
        for (const auto& [c2, s2] : tbl) {
            if (c1 != c2) {
                EXPECT_FALSE(s2.starts_with(s1));
            }
        }
    }

    const std::string encoded = original.encode(binary);
    EXPECT_EQ(original.decode(encoded), binary);

    HuffmanCodec moved(std::move(original));
    EXPECT_EQ(moved.decode(moved.encode(binary)), binary);
    EXPECT_TRUE(original.empty());
}

TEST(HuffmanTest, RejectsInvalidOrTruncatedBitstreams) {
    HuffmanCodec codec("abracadabra");
    EXPECT_THROW((void)codec.encode("z"), std::invalid_argument);
    EXPECT_THROW((void)codec.encode("aaaz"), std::invalid_argument);
    EXPECT_THROW((void)codec.decode("0102"), std::invalid_argument);

    // Truncated multi-bit code must throw rather than silently drop bits or read OOB.
    const auto tbl = codec.code_table();
    std::string longest;
    for (const auto& entry : tbl) {
        if (entry.second.size() > longest.size()) {
            longest = entry.second;
        }
    }
    ASSERT_GE(longest.size(), 2u);
    const std::string truncated_tail = longest.substr(0, longest.size() - 1);
    EXPECT_THROW((void)codec.decode(truncated_tail), std::invalid_argument);
    EXPECT_THROW((void)codec.decode(tbl.at('a') + truncated_tail), std::invalid_argument);
}

} // namespace
} // namespace algo::greedy

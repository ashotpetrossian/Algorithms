"""Unit tests for largest_suffix."""

from itertools import product
import unittest

from largest_suffix import largest_suffix, largest_suffix_index


def _brute_largest_suffix_index(s: str) -> int:
    if not s:
        return 0
    return max(range(len(s)), key=lambda i: s[i:])


class TestLargestSuffix(unittest.TestCase):
    def test_examples_edge_cases_and_indices(self) -> None:
        cases = [
            ("", 0, ""),
            ("a", 0, "a"),
            ("abab", 1, "bab"),
            ("leetcode", 3, "tcode"),
            ("cacacb", 4, "cb"),
            ("baac", 3, "c"),
            ("caca", 0, "caca"),
            ("zzzzzz", 0, "zzzzzz"),
            ("ababcb", 4, "cb"),
        ]
        for s, expected_idx, expected_suf in cases:
            self.assertEqual(largest_suffix_index(s), expected_idx)
            self.assertEqual(largest_suffix(s), expected_suf)

    def test_embedded_null_and_unicode_ordering(self) -> None:
        samples = [
            "banana",
            "mississippi",
            "abacabadabacaba",
            "zyxwvutsrqponmlkjihgfedcba",
            "aabbaabbaac",
            "cabababab",
            "a\x00b\x00c\x00a",
            "\x00\xff\xfe\xff",
            "\x7f\x80\x01\xff\x80",
            "a\u00ff\u0100\U0001f600b",
        ]
        for sample in samples:
            expected_idx = _brute_largest_suffix_index(sample)
            self.assertEqual(largest_suffix_index(sample), expected_idx)
            self.assertEqual(largest_suffix(sample), sample[expected_idx:])

    def test_exhaustive_small_alphabets_and_invariants(self) -> None:
        for alphabet, max_len in (("abc", 6), ("ab", 10)):
            for length in range(max_len + 1):
                for chars in product(alphabet, repeat=length):
                    s = "".join(chars)
                    expected_idx = _brute_largest_suffix_index(s)
                    idx = largest_suffix_index(s)
                    suf = largest_suffix(s)
                    self.assertEqual(idx, expected_idx)
                    self.assertEqual(suf, s[expected_idx:])
                    for p in range(len(s)):
                        if p != idx:
                            self.assertGreater(suf, s[p:])

    def test_large_repetitive_inputs(self) -> None:
        trailing_peak = "a" * 10000 + "b"
        self.assertEqual(largest_suffix_index(trailing_peak), 10000)
        self.assertEqual(largest_suffix(trailing_peak), "b")

        leading_peak = "b" + "a" * 10000
        self.assertEqual(largest_suffix_index(leading_peak), 0)
        self.assertEqual(largest_suffix(leading_peak), leading_peak)

        alternating = "ab" * 5000
        self.assertEqual(largest_suffix_index(alternating), 1)
        self.assertEqual(largest_suffix(alternating), alternating[1:])

        all_equal = "z" * 10000
        self.assertEqual(largest_suffix_index(all_equal), 0)


if __name__ == "__main__":
    unittest.main()

"""Unit tests for kmp."""

import unittest

from kmp import compute_lps, kmp_search


def _naive_search(text: str, pattern: str) -> list[int]:
    if not pattern or len(pattern) > len(text):
        return []
    m = len(pattern)
    return [i for i in range(len(text) - m + 1) if text[i : i + m] == pattern]


def _all_binary_strings(max_len: int) -> list[str]:
    res = [""]
    for length in range(1, max_len + 1):
        for mask in range(1 << length):
            res.append("".join("b" if (mask >> b) & 1 else "a" for b in range(length)))
    return res


class TestKmp(unittest.TestCase):
    def test_compute_lps(self) -> None:
        self.assertEqual(compute_lps(""), [])
        self.assertEqual(compute_lps("a"), [0])
        self.assertEqual(compute_lps("aaaa"), [0, 1, 2, 3])
        self.assertEqual(compute_lps("abcd"), [0, 0, 0, 0])
        self.assertEqual(compute_lps("ababd"), [0, 0, 1, 2, 0])
        self.assertEqual(compute_lps("ababcabab"), [0, 0, 1, 2, 0, 1, 2, 3, 4])
        self.assertEqual(compute_lps("aabaaab"), [0, 1, 0, 1, 2, 2, 3])
        self.assertEqual(compute_lps("a\x00a\x00a"), [0, 0, 1, 2, 3])

    def test_search_matches_and_overlaps(self) -> None:
        self.assertEqual(kmp_search("ababababd", "ababd"), [4])
        self.assertEqual(kmp_search("ababcabcabababd", "ababd"), [10])
        self.assertEqual(kmp_search("aaaaa", "aa"), [0, 1, 2, 3])
        self.assertEqual(kmp_search("abababa", "aba"), [0, 2, 4])
        self.assertEqual(kmp_search("abacada", "a"), [0, 2, 4, 6])
        self.assertEqual(kmp_search("ababd", "ababd"), [0])
        self.assertEqual(kmp_search("a", "a"), [0])

    def test_edge_cases_and_nul_bytes(self) -> None:
        self.assertEqual(kmp_search("", ""), [])
        self.assertEqual(kmp_search("", "a"), [])
        self.assertEqual(kmp_search("abc", ""), [])
        self.assertEqual(kmp_search("abcdef", "xyz"), [])
        self.assertEqual(kmp_search("abc", "abcdef"), [])

        with_nul = "a\x00b\x00a\x00b"
        self.assertEqual(kmp_search(with_nul, ""), [])
        self.assertEqual(kmp_search(with_nul, "\x00b"), [1, 5])
        self.assertEqual(kmp_search(with_nul, "a\x00b"), [0, 4])

    def test_lps_invariants_and_exhaustive_oracle(self) -> None:
        strings = _all_binary_strings(5)
        for p in strings:
            lps = compute_lps(p)
            self.assertEqual(len(lps), len(p))
            for i, val in enumerate(lps):
                self.assertLessEqual(val, i)
                self.assertEqual(p[:val], p[i + 1 - val : i + 1])
                for length in range(val + 1, i + 1):
                    self.assertNotEqual(p[:length], p[i + 1 - length : i + 1])

        for t in strings:
            for p in strings:
                self.assertEqual(kmp_search(t, p), _naive_search(t, p))


if __name__ == "__main__":
    unittest.main()

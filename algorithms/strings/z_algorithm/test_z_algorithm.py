"""Unit tests for z_algorithm."""

import unittest

from z_algorithm import compute_z, z_search


def _naive_z(s: str) -> list[int]:
    n = len(s)
    z = [0] * n
    for i in range(1, n):
        k = 0
        while i + k < n and s[k] == s[i + k]:
            k += 1
        z[i] = k
    return z


def _naive_search(text: str, pattern: str) -> list[int]:
    if not pattern or len(pattern) > len(text):
        return []
    m = len(pattern)
    return [i for i in range(len(text) - m + 1) if text[i : i + m] == pattern]


class TestZAlgorithm(unittest.TestCase):
    def test_compute_z_edge_and_classic_cases(self) -> None:
        self.assertEqual(compute_z(""), [])
        self.assertEqual(compute_z("a"), [0])
        self.assertEqual(compute_z("ab"), [0, 0])
        self.assertEqual(compute_z("aa"), [0, 1])
        self.assertEqual(compute_z("aabcaabxaaaz"), [0, 1, 0, 0, 3, 1, 0, 0, 2, 2, 1, 0])
        self.assertEqual(
            compute_z("aabxaabxcaabxaabx"),
            [0, 1, 0, 0, 4, 1, 0, 0, 0, 8, 1, 0, 0, 4, 1, 0, 0],
        )
        self.assertEqual(compute_z("aaaaa"), [0, 4, 3, 2, 1])
        self.assertEqual(compute_z("a\x00a\x00a"), [0, 0, 3, 0, 1])

    def test_z_search_edge_cases_and_special_chars(self) -> None:
        self.assertEqual(z_search("abc", ""), [])
        self.assertEqual(z_search("", "a"), [])
        self.assertEqual(z_search("", ""), [])
        self.assertEqual(z_search("ab", "abc"), [])
        self.assertEqual(z_search("abcdef", "xyz"), [])

        self.assertEqual(z_search("a", "a"), [0])
        self.assertEqual(z_search("a", "b"), [])
        self.assertEqual(z_search("abcdef", "abcdef"), [0])
        self.assertEqual(z_search("ababcabcabababd", "ababd"), [10])
        self.assertEqual(z_search("aaaaa", "aa"), [0, 1, 2, 3])

        self.assertEqual(z_search("price$10$10$20", "$10"), [5, 8])
        self.assertEqual(z_search("$$$", "$$"), [0, 1])
        self.assertEqual(z_search("a\x00b\x00a\x00b", "a\x00b"), [0, 4])

    def test_matches_naive_reference_and_z_invariants(self) -> None:
        corpus = [
            "",
            "x",
            "abacaba",
            "abaababaabaab",
            "aabcaabxaaaz",
            "aabxaabxcaabxaabx",
            "ababacababab",
            "$$$#$$$#$$$",
            "a\x00b\x00a\x00b\x00a",
        ]
        for s in corpus:
            z = compute_z(s)
            self.assertEqual(z, _naive_z(s))
            for i in range(1, len(s)):
                self.assertEqual(s[: z[i]], s[i : i + z[i]])
                if i + z[i] < len(s):
                    self.assertNotEqual(s[z[i]], s[i + z[i]])

        patterns = ["", "a", "aa", "aba", "aabx", "$$", "a\x00b"]
        for text in corpus:
            for pat in patterns:
                self.assertEqual(z_search(text, pat), _naive_search(text, pat))


if __name__ == "__main__":
    unittest.main()

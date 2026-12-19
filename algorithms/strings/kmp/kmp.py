"""Knuth-Morris-Pratt (KMP) exact string matching in O(n + m) time."""

from __future__ import annotations


def compute_lps(pattern: str) -> list[int]:
    """Compute the KMP prefix function (`lps`) array in O(m) worst-case time."""
    m = len(pattern)
    lps: list[int] = [0] * m
    length = 0
    for i in range(1, m):
        while length > 0 and pattern[i] != pattern[length]:
            length = lps[length - 1]
        if pattern[i] == pattern[length]:
            length += 1
            lps[i] = length
    return lps


def kmp_search(text: str, pattern: str) -> list[int]:
    """Return all 0-based starting indices of pattern in text (including overlaps) in O(n + m)."""
    n, m = len(text), len(pattern)
    if m == 0 or m > n:
        return []

    lps = compute_lps(pattern)
    matches: list[int] = []
    j = 0
    for i in range(n):
        while j > 0 and text[i] != pattern[j]:
            j = lps[j - 1]
        if text[i] == pattern[j]:
            j += 1
            if j == m:
                matches.append(i + 1 - m)
                j = lps[j - 1]
    return matches

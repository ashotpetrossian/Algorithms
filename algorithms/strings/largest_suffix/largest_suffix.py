"""Lexicographically Largest Suffix in O(n) time and O(1) extra space."""

from __future__ import annotations


def largest_suffix_index(s: str) -> int:
    """Return starting index of the lexicographically largest suffix of s in O(n) time, O(1) space."""
    n = len(s)
    if n <= 1:
        return 0

    i, j, k = 0, 1, 0
    while j + k < n:
        if s[i + k] == s[j + k]:
            k += 1
        elif s[i + k] < s[j + k]:
            # Suffixes in [i, i + k] lose to [j, j + k]; indices in (i, j) were already eliminated.
            i = max(i + k + 1, j)
            j = i + 1
            k = 0
        else:
            # Suffixes in [j, j + k] lose to [i, i + k].
            j += k + 1
            k = 0
    return i


def largest_suffix(s: str) -> str:
    """Return the lexicographically largest suffix of s."""
    return s[largest_suffix_index(s):]

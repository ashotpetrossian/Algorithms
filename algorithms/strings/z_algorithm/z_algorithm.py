"""Z-Algorithm (Z-array construction and delimiter-free O(n + m) pattern search)."""

from __future__ import annotations


def compute_z(s: str) -> list[int]:
    """Return Z-array where z[i] is LCP(s, s[i:]) for i >= 1, and z[0] = 0."""
    n = len(s)
    z = [0] * n
    l = r = 0
    for i in range(1, n):
        k = min(r - i, z[i - l]) if i < r else 0
        while i + k < n and s[k] == s[i + k]:
            k += 1
        z[i] = k
        if i + k > r:
            l, r = i, i + k
    return z


def z_search(text: str, pattern: str) -> list[int]:
    """Find all starting indices of pattern in text in O(n + m) with no sentinel character."""
    n, m = len(text), len(pattern)
    if m == 0 or m > n:
        return []

    pz = compute_z(pattern)
    matches: list[int] = []
    l = r = 0
    for i in range(n - m + 1):
        k = min(r - i, pz[i - l]) if i < r else 0
        while k < m and text[i + k] == pattern[k]:
            k += 1
        if k == m:
            matches.append(i)
        if i + k > r:
            l, r = i, i + k
    return matches

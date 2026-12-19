"""Erdos-Gallai theorem check for simple-graph degree sequences in O(n) time."""

from __future__ import annotations

from collections.abc import Sequence


def is_graphical_sequence(degrees: Sequence[int]) -> bool:
    """Return True iff `degrees` is the degree sequence of a simple undirected graph.

    Runs in O(n) time and O(n) space via counting sort and a monotone two-pointer
    evaluation of the Erdos-Gallai inequalities. Does not mutate `degrees`.
    """
    n = len(degrees)
    if n == 0:
        return True

    freq = [0] * n
    total_degree = 0
    for deg in degrees:
        if deg < 0 or deg >= n:
            return False
        total_degree += deg
        freq[deg] += 1

    if total_degree % 2 != 0:
        return False
    if total_degree == 0:
        return True

    # Counting sort into non-increasing order in O(n).
    sorted_deg: list[int] = []
    for val in range(n - 1, -1, -1):
        count = freq[val]
        if count:
            sorted_deg.extend([val] * count)

    suffix_sum = [0] * (n + 1)
    for i in range(n - 1, -1, -1):
        suffix_sum[i] = suffix_sum[i + 1] + sorted_deg[i]

    # Two-pointer check for k = 1..n; w tracks the prefix where sorted_deg[i] >= k.
    prefix_sum = 0
    w = n
    for k in range(1, n + 1):
        prefix_sum += sorted_deg[k - 1]
        while w > 0 and sorted_deg[w - 1] < k:
            w -= 1
        split = w if w > k else k
        rhs = k * (k - 1) + k * (split - k) + suffix_sum[split]
        if prefix_sum > rhs:
            return False

    return True

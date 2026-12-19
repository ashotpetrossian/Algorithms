"""Binomial Coefficient C(n, k) in k' = min(k, n - k) multiplicative steps with GCD cancellation."""

from __future__ import annotations

import math


def binomial(n: int, k: int) -> int:
    """Compute C(n, k) = n! / (k! * (n - k)!).

    Returns 0 if k < 0 or k > n. Raises ValueError if n < 0.
    """
    if n < 0:
        raise ValueError("binomial: n must be non-negative")
    if k < 0 or k > n:
        return 0

    k = min(k, n - k)
    res = 1
    for i in range(1, k + 1):
        num = n - k + i
        den = i
        g1 = math.gcd(num, den)
        num //= g1
        den //= g1
        g2 = math.gcd(res, den)
        res //= g2  # Remaining denominator is always 1 since C(n - k + i, i) is an integer.
        res *= num
    return res

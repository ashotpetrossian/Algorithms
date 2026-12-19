"""Euclidean GCD, LCM, and Extended Euclidean (Bezout coefficients) algorithms."""

from __future__ import annotations

from dataclasses import dataclass


@dataclass(frozen=True)
class ExtendedGcdResult:
    """Result of extended_gcd(a, b): non-negative g and Bezout coefficients (x, y)."""

    g: int
    x: int
    y: int


def gcd(a: int, b: int) -> int:
    """Return non-negative greatest common divisor of a and b."""
    x, y = abs(a), abs(b)
    while y != 0:
        x, y = y, x % y
    return x


def lcm(a: int, b: int) -> int:
    """Return non-negative least common multiple of a and b (0 if either is 0)."""
    ua, ub = abs(a), abs(b)
    if ua == 0 or ub == 0:
        return 0
    return (ua // gcd(ua, ub)) * ub


def extended_gcd(a: int, b: int) -> ExtendedGcdResult:
    """Return (g, x, y) with g >= 0 such that a * x + b * y == g.

    Operates on non-negative magnitudes and adjusts output signs to match
    C++ truncating-division Bezout coefficient selection.
    """
    old_r, r = abs(a), abs(b)
    old_s, s = 1, 0
    old_t, t = 0, 1
    while r != 0:
        q = old_r // r
        old_r, r = r, old_r - q * r
        old_s, s = s, old_s - q * s
        old_t, t = t, old_t - q * t
    x = -old_s if a < 0 else old_s
    y = -old_t if b < 0 else old_t
    return ExtendedGcdResult(old_r, x, y)

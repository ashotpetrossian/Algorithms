"""Prime Factorization via overflow-safe O(sqrt(n)) trial division."""

from __future__ import annotations

from dataclasses import dataclass


@dataclass(frozen=True)
class PrimeFactor:
    prime: int
    exponent: int


def prime_factorize(n: int) -> list[PrimeFactor]:
    """Return sorted (prime, exponent) pairs whose product equals n. Empty for n < 2."""
    if n < 0:
        raise ValueError("prime_factorize: n must be non-negative")
    if n < 2:
        return []

    factors: list[PrimeFactor] = []
    if n % 2 == 0:
        exp = 0
        while n % 2 == 0:
            n //= 2
            exp += 1
        factors.append(PrimeFactor(2, exp))

    d = 3
    while d * d <= n:
        if n % d == 0:
            exp = 0
            while n % d == 0:
                n //= d
                exp += 1
            factors.append(PrimeFactor(d, exp))
        d += 2

    if n > 1:
        factors.append(PrimeFactor(n, 1))
    return factors


def is_prime(n: int) -> bool:
    """Deterministic 6k +/- 1 primality check in O(sqrt(n))."""
    if n < 2:
        return False
    if n in (2, 3):
        return True
    if n % 2 == 0 or n % 3 == 0:
        return False
    d = 5
    while d * d <= n:
        if n % d == 0 or n % (d + 2) == 0:
            return False
        d += 6
    return True

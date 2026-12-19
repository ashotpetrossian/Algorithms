"""Sieve of Eratosthenes generating all primes up to limit in O(n log log n) time."""

from __future__ import annotations

from math import isqrt


def sieve_is_prime(limit: int) -> list[bool]:
    """Return boolean list of length limit + 1 where result[x] is True iff x is prime."""
    if isinstance(limit, bool) or not isinstance(limit, int):
        raise TypeError("sieve_is_prime: limit must be an integer")
    if limit < 0:
        raise ValueError("sieve_is_prime: limit must be non-negative")

    is_prime = [True] * (limit + 1)
    is_prime[0] = False
    if limit >= 1:
        is_prime[1] = False

    if limit >= 4:
        is_prime[4::2] = [False] * ((limit - 4) // 2 + 1)

    bound = isqrt(limit)
    for i in range(3, bound + 1, 2):
        if is_prime[i]:
            start = i * i
            step = i * 2
            is_prime[start::step] = [False] * ((limit - start) // step + 1)
    return is_prime


def primes_up_to(limit: int) -> list[int]:
    """Return all prime numbers <= limit in ascending order."""
    table = sieve_is_prime(limit)
    if limit < 2:
        return []
    return [2, *(x for x in range(3, limit + 1, 2) if table[x])]

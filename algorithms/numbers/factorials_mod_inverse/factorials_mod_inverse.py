"""Precomputed Factorials and Modular Inverse Factorials for O(1) nCr / nPr queries."""

from __future__ import annotations


_MILLER_RABIN_BASES = (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37)


def _is_prime(p: int) -> bool:
    """Primality check (deterministic for all p < 3.317e24 via 12 prime bases)."""
    if p < 2:
        return False
    for base in _MILLER_RABIN_BASES:
        if p == base:
            return True
        if p % base == 0:
            return False
    if p < 41 * 41:
        return True

    d = p - 1
    s = (d & -d).bit_length() - 1
    d >>= s
    for base in _MILLER_RABIN_BASES:
        x = pow(base, d, p)
        if x == 1 or x == p - 1:
            continue
        for _ in range(s - 1):
            x = (x * x) % p
            if x == p - 1:
                break
            if x == 1:
                return False
        else:
            return False
    return True


class ModCombinatorics:
    """O(max_n + log p) precomputation of i! and (i!)^-1 mod prime p."""

    def __init__(self, max_n: int, prime_mod: int = 1_000_000_007) -> None:
        if max_n < 0:
            raise ValueError("max_n must be non-negative")
        if not _is_prime(prime_mod):
            raise ValueError("modulus must be a prime >= 2")
        if max_n >= prime_mod:
            raise ValueError("max_n must be strictly less than prime modulus")

        self.max_n = max_n
        self.mod = prime_mod
        self.fact = [1] * (max_n + 1)
        self.inv_fact = [1] * (max_n + 1)

        for i in range(1, max_n + 1):
            self.fact[i] = (self.fact[i - 1] * i) % prime_mod

        self.inv_fact[max_n] = pow(self.fact[max_n], prime_mod - 2, prime_mod)
        for i in range(max_n, 0, -1):
            self.inv_fact[i - 1] = (self.inv_fact[i] * i) % prime_mod

    def factorial(self, n: int) -> int:
        self._check(n)
        return self.fact[n]

    def inv_factorial(self, n: int) -> int:
        self._check(n)
        return self.inv_fact[n]

    def ncr(self, n: int, r: int) -> int:
        self._check(n)
        if r < 0 or r > n:
            return 0
        return (self.fact[n] * self.inv_fact[r] % self.mod) * self.inv_fact[n - r] % self.mod

    def npr(self, n: int, r: int) -> int:
        self._check(n)
        if r < 0 or r > n:
            return 0
        return (self.fact[n] * self.inv_fact[n - r]) % self.mod

    def _check(self, n: int) -> None:
        if n < 0 or n > self.max_n:
            raise IndexError(f"n={n} outside [0, {self.max_n}]")

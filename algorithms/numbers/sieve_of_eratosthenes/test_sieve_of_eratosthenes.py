"""Unit tests for sieve_of_eratosthenes."""

from __future__ import annotations

import math
import unittest
from typing import Any

from sieve_of_eratosthenes import primes_up_to, sieve_is_prime


def _is_prime_trial(n: int) -> bool:
    if n < 2:
        return False
    if n == 2:
        return True
    if n % 2 == 0:
        return False
    return all(n % d != 0 for d in range(3, math.isqrt(n) + 1, 2))


class TestSieveOfEratosthenes(unittest.TestCase):
    def test_small_and_boundary_limits(self) -> None:
        self.assertEqual(primes_up_to(0), [])
        self.assertEqual(primes_up_to(1), [])
        self.assertEqual(primes_up_to(2), [2])

        self.assertEqual(sieve_is_prime(0), [False])
        self.assertEqual(sieve_is_prime(1), [False, False])
        self.assertEqual(sieve_is_prime(2), [False, False, True])
        self.assertEqual(sieve_is_prime(3), [False, False, True, True])
        self.assertEqual(sieve_is_prime(4), [False, False, True, True, False])

        exp30 = [2, 3, 5, 7, 11, 13, 17, 19, 23, 29]
        self.assertEqual(primes_up_to(29), exp30)
        self.assertEqual(primes_up_to(30), exp30)

    def test_prime_square_boundaries(self) -> None:
        for p in (2, 3, 5, 7, 11, 13):
            sq = p * p
            table = sieve_is_prime(sq)
            self.assertEqual(len(table), sq + 1)
            self.assertTrue(table[p])
            self.assertFalse(table[sq])
            self.assertEqual(primes_up_to(sq), primes_up_to(sq - 1))
        self.assertFalse(sieve_is_prime(27)[27])

    def test_exact_prime_counts(self) -> None:
        self.assertEqual(len(primes_up_to(100)), 25)
        self.assertEqual(len(primes_up_to(1000)), 168)
        self.assertEqual(len(primes_up_to(10_000)), 1229)

    def test_invalid_inputs(self) -> None:
        for fn in (sieve_is_prime, primes_up_to):
            for bad_val in (-1, -100):
                with self.assertRaises(ValueError):
                    fn(bad_val)
            bad_types: tuple[Any, ...] = (True, False, 3.5, "10")
            for bad_type in bad_types:
                with self.assertRaises(TypeError):
                    fn(bad_type)

    def test_matches_trial_division_and_table_consistency(self) -> None:
        limit = 2000
        table = sieve_is_prime(limit)
        primes = primes_up_to(limit)

        self.assertEqual(len(table), limit + 1)
        expected = [x for x in range(limit + 1) if _is_prime_trial(x)]
        for x in range(limit + 1):
            self.assertEqual(table[x], _is_prime_trial(x))
        self.assertEqual(primes, expected)
        self.assertTrue(all(a < b for a, b in zip(primes, primes[1:])))

        for n in range(61):
            t = sieve_is_prime(n)
            self.assertEqual(primes_up_to(n), [i for i, flag in enumerate(t) if flag])


if __name__ == "__main__":
    unittest.main()

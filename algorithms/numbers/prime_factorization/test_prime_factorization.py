"""Unit tests for prime_factorization."""

import unittest

from prime_factorization import PrimeFactor, is_prime, prime_factorize


class TestPrimeFactorization(unittest.TestCase):
    def test_edges_and_composites(self) -> None:
        self.assertEqual(prime_factorize(0), [])
        self.assertEqual(prime_factorize(1), [])
        self.assertEqual(prime_factorize(2), [PrimeFactor(2, 1)])
        self.assertEqual(prime_factorize(3), [PrimeFactor(3, 1)])
        self.assertEqual(prime_factorize(64), [PrimeFactor(2, 6)])
        self.assertEqual(prime_factorize(360), [PrimeFactor(2, 3), PrimeFactor(3, 2), PrimeFactor(5, 1)])
        self.assertEqual(prime_factorize(997), [PrimeFactor(997, 1)])
        self.assertEqual(prime_factorize(997 * 997), [PrimeFactor(997, 2)])
        self.assertEqual(prime_factorize(2_147_483_647), [PrimeFactor(2_147_483_647, 1)])
        self.assertEqual(prime_factorize(1 << 63), [PrimeFactor(2, 63)])
        self.assertEqual(
            prime_factorize((1 << 64) - 1),
            [
                PrimeFactor(3, 1),
                PrimeFactor(5, 1),
                PrimeFactor(17, 1),
                PrimeFactor(257, 1),
                PrimeFactor(641, 1),
                PrimeFactor(65537, 1),
                PrimeFactor(6700417, 1),
            ],
        )
        with self.assertRaises(ValueError):
            prime_factorize(-5)

    def test_is_prime_boundaries(self) -> None:
        for non_prime in (-5, -1, 0, 1, 4, 9, 25, 49, 997 * 997, 2_147_483_646, (1 << 64) - 1):
            self.assertFalse(is_prime(non_prime))
        for prime in (2, 3, 5, 7, 997, 2_147_483_647):
            self.assertTrue(is_prime(prime))

    def test_reconstruction_and_sorted_uniqueness(self) -> None:
        for n in range(2, 501):
            prod = 1
            prev_prime = 0
            for pf in prime_factorize(n):
                self.assertGreater(pf.prime, prev_prime)
                self.assertGreaterEqual(pf.exponent, 1)
                self.assertTrue(is_prime(pf.prime))
                prod *= pf.prime ** pf.exponent
                prev_prime = pf.prime
            self.assertEqual(prod, n)


if __name__ == "__main__":
    unittest.main()

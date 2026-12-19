"""Unit tests for binomial_coefficient."""

import math
import unittest

from binomial_coefficient import binomial


class TestBinomialCoefficient(unittest.TestCase):
    def test_basic_and_symmetry(self) -> None:
        self.assertEqual(binomial(0, 0), 1)
        self.assertEqual(binomial(1, 0), 1)
        self.assertEqual(binomial(1, 1), 1)
        self.assertEqual(binomial(5, 0), 1)
        self.assertEqual(binomial(5, 5), 1)
        self.assertEqual(binomial(5, 2), 10)
        self.assertEqual(binomial(5, 3), 10)
        self.assertEqual(binomial(10, 4), 210)
        self.assertEqual(binomial(10, 6), 210)
        self.assertEqual(binomial(20, 10), 184_756)

    def test_pascals_identity_and_matches_math_comb(self) -> None:
        for n in range(0, 26):
            row_sum = 0
            for k in range(0, n + 1):
                val = binomial(n, k)
                self.assertEqual(val, math.comb(n, k))
                self.assertEqual(val, binomial(n, n - k))
                if 0 < k < n:
                    self.assertEqual(val, binomial(n - 1, k - 1) + binomial(n - 1, k))
                row_sum += val
            self.assertEqual(row_sum, 1 << n)

    def test_large_exact_and_arbitrary_precision(self) -> None:
        self.assertEqual(binomial(62, 31), 465_428_353_255_261_088)
        self.assertEqual(binomial(66, 33), 7_219_428_434_016_265_740)
        self.assertEqual(binomial(67, 33), 14_226_520_737_620_288_370)
        self.assertEqual(binomial(70, 35), math.comb(70, 35))
        self.assertEqual(binomial(100, 50), math.comb(100, 50))

        huge_n = 10**12
        self.assertEqual(binomial(huge_n, 0), 1)
        self.assertEqual(binomial(huge_n, 1), huge_n)
        self.assertEqual(binomial(huge_n, huge_n - 1), huge_n)
        self.assertEqual(binomial(huge_n, 2), math.comb(huge_n, 2))
        self.assertEqual(binomial(huge_n, huge_n - 2), math.comb(huge_n, 2))

    def test_out_of_range_and_invalid(self) -> None:
        self.assertEqual(binomial(5, 6), 0)
        self.assertEqual(binomial(5, -1), 0)
        self.assertEqual(binomial(0, 1), 0)
        self.assertEqual(binomial(0, -1), 0)
        for bad_n, k in [(-1, 0), (-1, -1), (-100, 5)]:
            with self.assertRaises(ValueError):
                binomial(bad_n, k)


if __name__ == "__main__":
    unittest.main()

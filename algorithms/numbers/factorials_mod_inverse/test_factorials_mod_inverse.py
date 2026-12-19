"""Unit tests for factorials_mod_inverse."""

import unittest

from factorials_mod_inverse import ModCombinatorics


class TestModCombinatorics(unittest.TestCase):
    def test_precomputes_factorials_and_inverses(self) -> None:
        mod = 1_000_000_007
        comb = ModCombinatorics(1000, mod)
        self.assertEqual(comb.max_n, 1000)
        self.assertEqual(comb.mod, mod)
        self.assertEqual(comb.factorial(0), 1)
        self.assertEqual(comb.factorial(5), 120)
        self.assertEqual(comb.inv_factorial(0), 1)
        for i in range(51):
            self.assertEqual((comb.factorial(i) * comb.inv_factorial(i)) % mod, 1)
        self.assertEqual((comb.factorial(1000) * comb.inv_factorial(1000)) % mod, 1)

        small = ModCombinatorics(5, 11)
        self.assertEqual([small.factorial(i) for i in range(6)], [1, 1, 2, 6, 2, 10])
        self.assertEqual([small.inv_factorial(i) for i in range(6)], [1, 1, 6, 2, 6, 10])
        self.assertEqual(small.ncr(5, 2), 10)
        self.assertEqual(small.ncr(4, 2), 6)

    def test_ncr_and_npr_identities_and_edges(self) -> None:
        mod = 1_000_000_007
        comb = ModCombinatorics(1000, mod)
        self.assertEqual(comb.ncr(0, 0), 1)
        self.assertEqual(comb.npr(0, 0), 1)
        self.assertEqual(comb.ncr(0, 1), 0)
        self.assertEqual(comb.npr(0, 1), 0)
        self.assertEqual(comb.ncr(5, 0), 1)
        self.assertEqual(comb.ncr(5, 5), 1)
        self.assertEqual(comb.ncr(10, 4), 210)
        self.assertEqual(comb.npr(5, 0), 1)
        self.assertEqual(comb.npr(5, 3), 60)
        self.assertEqual(comb.npr(5, 5), 120)
        self.assertEqual(comb.ncr(5, 6), 0)
        self.assertEqual(comb.ncr(5, -1), 0)
        self.assertEqual(comb.npr(5, 6), 0)
        self.assertEqual(comb.npr(5, -1), 0)

        for n in range(1, 21):
            for r in range(1, n):
                self.assertEqual(comb.ncr(n, r), (comb.ncr(n - 1, r - 1) + comb.ncr(n - 1, r)) % mod)
                self.assertEqual(comb.ncr(n, r), comb.ncr(n, n - r))
                self.assertEqual(comb.npr(n, r), (comb.ncr(n, r) * comb.factorial(r)) % mod)
        self.assertEqual(comb.ncr(1000, 500), (comb.ncr(999, 499) + comb.ncr(999, 500)) % mod)

    def test_boundary_and_large_prime_moduli(self) -> None:
        zero_mod2 = ModCombinatorics(0, 2)
        self.assertEqual(zero_mod2.factorial(0), 1)
        self.assertEqual(zero_mod2.inv_factorial(0), 1)
        self.assertEqual(zero_mod2.ncr(0, 0), 1)
        self.assertEqual(zero_mod2.ncr(0, 1), 0)

        one_mod2 = ModCombinatorics(1, 2)
        self.assertEqual(one_mod2.ncr(1, 0), 1)
        self.assertEqual(one_mod2.ncr(1, 1), 1)
        self.assertEqual(one_mod2.npr(1, 1), 1)

        mersenne61 = (1 << 61) - 1
        large = ModCombinatorics(50, mersenne61)
        self.assertEqual(large.ncr(10, 4), 210)
        self.assertEqual((large.factorial(50) * large.inv_factorial(50)) % mersenne61, 1)

    def test_validation_and_bounds(self) -> None:
        for bad_mod in (-7, 0, 1, 12, 561, 341_550_071_728_321):
            with self.assertRaises(ValueError):
                ModCombinatorics(10, bad_mod)
        for bad_n, mod in ((-1, 7), (7, 7), (8, 7)):
            with self.assertRaises(ValueError):
                ModCombinatorics(bad_n, mod)

        comb = ModCombinatorics(5, 13)
        for bad_n in (-1, 6):
            with self.assertRaises(IndexError):
                comb.factorial(bad_n)
            with self.assertRaises(IndexError):
                comb.inv_factorial(bad_n)
            with self.assertRaises(IndexError):
                comb.ncr(bad_n, 2)
            with self.assertRaises(IndexError):
                comb.ncr(bad_n, 10)
            with self.assertRaises(IndexError):
                comb.npr(bad_n, 2)


if __name__ == "__main__":
    unittest.main()

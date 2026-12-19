"""Unit tests for binary_exponentiation."""

import unittest

from binary_exponentiation import int_pow, mod_pow


class TestBinaryExponentiation(unittest.TestCase):
    def test_basic_and_edge_cases(self) -> None:
        self.assertEqual(mod_pow(2, 0, 1_000_000_007), 1)
        self.assertEqual(mod_pow(0, 0, 1_000_000_007), 1)
        self.assertEqual(mod_pow(0, 15, 1_000_000_007), 0)
        self.assertEqual(mod_pow(3, 13, 100), 23)
        self.assertEqual(mod_pow(3, 13, 1_000_000_007), 1_594_323)
        self.assertEqual(mod_pow(5, 0, 1), 0)
        self.assertEqual(mod_pow(5, 10, 1), 0)
        self.assertEqual(mod_pow(-5, 0, 7), 1)
        self.assertEqual(mod_pow(-2, 3, 7), 6)
        self.assertEqual(mod_pow(-2, 4, 7), 2)

        self.assertEqual(int_pow(0, 0), 1)
        self.assertEqual(int_pow(0, 10), 0)
        self.assertEqual(int_pow(5, 0), 1)
        self.assertEqual(int_pow(3, 13), 1_594_323)
        self.assertEqual(int_pow(-2, 5), -32)
        self.assertEqual(int_pow(-1, 999), -1)
        self.assertEqual(int_pow(-1, 1000), 1)
        self.assertEqual(int_pow(3, 100), 3**100)

    def test_large_modulus_fermat(self) -> None:
        prime = 1_000_000_007
        self.assertEqual(mod_pow(7, prime - 1, prime), 1)
        huge_mod = 1_000_000_000_000_000_003
        self.assertEqual(mod_pow(huge_mod - 1, 2, huge_mod), 1)
        self.assertEqual(mod_pow(huge_mod - 1, 3, huge_mod), huge_mod - 1)

    def test_matches_builtin_pow_and_laws(self) -> None:
        for base in range(-10, 11):
            for mod in range(1, 20):
                for exp in range(0, 15):
                    self.assertEqual(mod_pow(base, exp, mod), pow(base, exp, mod))

        for base in (-12345, -1, 7, 987_654_321):
            for mod in (1, 97, 1_000_000_007):
                x, y = 19, 27
                self.assertEqual(
                    mod_pow(base, x + y, mod),
                    (mod_pow(base, x, mod) * mod_pow(base, y, mod)) % mod,
                )
                self.assertEqual(
                    mod_pow(base, x * y, mod),
                    mod_pow(mod_pow(base, x, mod), y, mod),
                )

    def test_invalid_inputs(self) -> None:
        with self.assertRaises(ValueError):
            mod_pow(2, 5, 0)
        with self.assertRaises(ValueError):
            mod_pow(2, 5, -7)
        with self.assertRaises(ValueError):
            mod_pow(2, -1, 7)
        with self.assertRaises(ValueError):
            int_pow(2, -3)


if __name__ == "__main__":
    unittest.main()

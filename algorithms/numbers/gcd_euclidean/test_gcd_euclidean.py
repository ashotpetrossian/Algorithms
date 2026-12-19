"""Unit tests for gcd_euclidean."""

import unittest

from gcd_euclidean import ExtendedGcdResult, extended_gcd, gcd, lcm


class TestGcdEuclidean(unittest.TestCase):
    def test_gcd_basic_zero_and_negatives(self) -> None:
        self.assertEqual(gcd(48, 18), 6)
        self.assertEqual(gcd(18, 48), 6)
        self.assertEqual(gcd(17, 13), 1)
        self.assertEqual(gcd(12, 12), 12)
        self.assertEqual(gcd(-12, 12), 12)
        self.assertEqual(gcd(-12, -12), 12)
        self.assertEqual(gcd(0, 0), 0)
        self.assertEqual(gcd(0, 25), 25)
        self.assertEqual(gcd(25, 0), 25)
        self.assertEqual(gcd(0, -25), 25)
        self.assertEqual(gcd(-25, 0), 25)
        self.assertEqual(gcd(-48, 18), 6)
        self.assertEqual(gcd(48, -18), 6)
        self.assertEqual(gcd(-48, -18), 6)
        self.assertEqual(gcd(-(1 << 63), -(1 << 63)), 1 << 63)
        self.assertEqual(gcd(-(1 << 100), 1 << 60), 1 << 60)

        # Consecutive Fibonacci numbers (worst-case runtime) are always coprime.
        f_prev, f_curr = 1, 1
        for _ in range(2, 100):
            f_prev, f_curr = f_curr, f_prev + f_curr
            self.assertEqual(gcd(f_curr, f_prev), 1)

    def test_lcm_zero_negatives_and_large_ints(self) -> None:
        self.assertEqual(lcm(12, 18), 36)
        self.assertEqual(lcm(48, 18), 144)
        self.assertEqual(lcm(-12, 18), 36)
        self.assertEqual(lcm(12, -18), 36)
        self.assertEqual(lcm(-12, -18), 36)
        self.assertEqual(lcm(0, 0), 0)
        self.assertEqual(lcm(0, 15), 0)
        self.assertEqual(lcm(15, 0), 0)
        self.assertEqual(lcm(-(1 << 63), 0), 0)

        # Identity: gcd(a, b) * lcm(a, b) == abs(a * b)
        for a, b in [(48, 18), (-35, 15), (10**12 + 3, 10**12 + 39)]:
            self.assertEqual(gcd(a, b) * lcm(a, b), abs(a * b))

    def test_extended_gcd_bezout_and_cpp_parity(self) -> None:
        self.assertEqual(extended_gcd(48, 18), ExtendedGcdResult(6, -1, 3))
        self.assertEqual(extended_gcd(-48, 18), ExtendedGcdResult(6, 1, 3))
        self.assertEqual(extended_gcd(48, -18), ExtendedGcdResult(6, -1, -3))
        self.assertEqual(extended_gcd(-48, -18), ExtendedGcdResult(6, 1, -3))
        self.assertEqual(extended_gcd(-5, 2), ExtendedGcdResult(1, -1, -2))
        self.assertEqual(extended_gcd(0, 0), ExtendedGcdResult(0, 1, 0))

        pairs = [
            (48, 18),
            (35, 15),
            (17, 13),
            (-17, 13),
            (17, -13),
            (-48, 18),
            (48, -18),
            (-48, -18),
            (-5, 2),
            (0, 0),
            (0, 9),
            (9, 0),
            (0, -9),
            (-9, 0),
            (1, 1),
            (-1, -1),
            (12, 12),
            (-12, 12),
            (6765, 4181),
            (-(1 << 63), -(1 << 63)),
            (1 << 80, (1 << 80) - 1),
        ]
        for a, b in pairs:
            res = extended_gcd(a, b)
            self.assertGreaterEqual(res.g, 0)
            self.assertEqual(res.g, gcd(a, b))
            self.assertEqual(a * res.x + b * res.y, res.g)
            if res.g > 0:
                self.assertEqual(a % res.g, 0)
                self.assertEqual(b % res.g, 0)

        # Modular inverse verification.
        mod = 10**9 + 7
        for a in (3, 17, 123456789, -42):
            res = extended_gcd(a, mod)
            self.assertEqual(res.g, 1)
            self.assertEqual((a * res.x) % mod, 1)


if __name__ == "__main__":
    unittest.main()

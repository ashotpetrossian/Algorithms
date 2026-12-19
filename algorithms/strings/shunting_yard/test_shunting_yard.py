"""Unit tests for shunting_yard."""

import unittest

from shunting_yard import evaluate_postfix, infix_to_postfix


class TestShuntingYard(unittest.TestCase):
    def test_precedence_and_right_associativity(self) -> None:
        rpn = infix_to_postfix("3 + 4 * 2 / ( 1 - 5 ) ^ 2 ^ 3")
        self.assertEqual(rpn, ["3", "4", "2", "*", "1", "5", "-", "2", "3", "^", "^", "/", "+"])
        self.assertAlmostEqual(evaluate_postfix(rpn), 3.0001220703125)

        anim_rpn = infix_to_postfix("3 + 4 * (2 ^ 3 - 1)")
        self.assertEqual(anim_rpn, ["3", "4", "2", "3", "^", "1", "-", "*", "+"])
        self.assertAlmostEqual(evaluate_postfix(anim_rpn), 31.0)

        self.assertEqual(infix_to_postfix("2 ^ 3 ^ 2"), ["2", "3", "2", "^", "^"])
        self.assertAlmostEqual(evaluate_postfix(infix_to_postfix("2 ^ 3 ^ 2")), 512.0)
        self.assertAlmostEqual(evaluate_postfix(infix_to_postfix("(10 + 20) * 3 - 5")), 85.0)
        self.assertAlmostEqual(evaluate_postfix(infix_to_postfix("((10 + 20)) * ((3 - 1))")), 60.0)

    def test_left_associativity_decimals_variables_and_whitespace(self) -> None:
        self.assertEqual(infix_to_postfix("10 - 3 - 2"), ["10", "3", "-", "2", "-"])
        self.assertAlmostEqual(evaluate_postfix(infix_to_postfix("10 - 3 - 2")), 5.0)
        self.assertEqual(infix_to_postfix("24 / 4 / 2"), ["24", "4", "/", "2", "/"])
        self.assertAlmostEqual(evaluate_postfix(infix_to_postfix("24 / 4 / 2")), 3.0)
        self.assertAlmostEqual(evaluate_postfix(infix_to_postfix("12 / 3 * 2 + 5 - 1")), 12.0)

        self.assertEqual(infix_to_postfix("(\talpha\n+ 12.5) * 4"), ["alpha", "12.5", "+", "4", "*"])
        self.assertEqual(infix_to_postfix("var_1 + _x2 * 10"), ["var_1", "_x2", "10", "*", "+"])
        self.assertAlmostEqual(evaluate_postfix(infix_to_postfix(".5 + 2.")), 2.5)
        self.assertAlmostEqual(evaluate_postfix(infix_to_postfix("42")), 42.0)
        self.assertEqual(infix_to_postfix(""), [])
        self.assertEqual(infix_to_postfix(" \t\r\n "), [])

        self.assertAlmostEqual(evaluate_postfix(infix_to_postfix("0 ^ 0")), 1.0)
        self.assertAlmostEqual(evaluate_postfix(infix_to_postfix("0 ^ 3")), 0.0)
        self.assertAlmostEqual(evaluate_postfix(["-2", "3", "^"]), -8.0)
        self.assertAlmostEqual(evaluate_postfix(infix_to_postfix("4 ^ 0.5")), 2.0)

    def test_errors(self) -> None:
        for bad in ["(3 + 4", "3 + 4)", ")(", "3 + 4))", "3 @ 4", ".", "3 + .", "1.2.3 + 4", "1..2"]:
            with self.assertRaises(ValueError):
                infix_to_postfix(bad)
        for bad_rpn in [
            [],
            ["+"],
            ["3", "+"],
            ["3", "4"],
            ["3", "4", "5", "+"],
            infix_to_postfix("5 / 0"),
            ["5", "-0.0", "/"],
            ["0", "-1", "^"],
            ["-2", "0.5", "^"],
            ["10", "1000", "^"],
        ]:
            with self.assertRaises(ValueError):
                evaluate_postfix(bad_rpn)
        for bad_tok in ["", "alpha", "(", "3a", " 3", "3 ", "0x10", "1_000", "inf", "nan", "1e500"]:
            with self.assertRaises(ValueError):
                evaluate_postfix([bad_tok])


if __name__ == "__main__":
    unittest.main()

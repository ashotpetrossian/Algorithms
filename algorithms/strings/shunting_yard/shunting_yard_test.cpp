#include "shunting_yard.hpp"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

namespace algo::strings {
namespace {

TEST(ShuntingYardTest, PrecedenceParenthesesAndRightAssociativePower) {
    // Classic Wikipedia test: 3 + 4 * 2 / (1 - 5) ^ 2 ^ 3
    const auto rpn = infix_to_postfix("3 + 4 * 2 / ( 1 - 5 ) ^ 2 ^ 3");
    const std::vector<std::string> expected = {
        "3", "4", "2", "*", "1", "5", "-", "2", "3", "^", "^", "/", "+"
    };
    EXPECT_EQ(rpn, expected);
    EXPECT_DOUBLE_EQ(evaluate_postfix(rpn), 3.0001220703125);

    // Animated example: 3 + 4 * (2 ^ 3 - 1) = 31
    const auto anim_rpn = infix_to_postfix("3 + 4 * (2 ^ 3 - 1)");
    EXPECT_EQ(anim_rpn, (std::vector<std::string>{"3", "4", "2", "3", "^", "1", "-", "*", "+"}));
    EXPECT_DOUBLE_EQ(evaluate_postfix(anim_rpn), 31.0);

    // 2 ^ 3 ^ 2 = 2 ^ (3 ^ 2) = 512 (right-associative!)
    EXPECT_EQ(infix_to_postfix("2 ^ 3 ^ 2"), (std::vector<std::string>{"2", "3", "2", "^", "^"}));
    EXPECT_DOUBLE_EQ(evaluate_postfix(infix_to_postfix("2 ^ 3 ^ 2")), 512.0);
    EXPECT_DOUBLE_EQ(evaluate_postfix(infix_to_postfix("(10 + 20) * 3 - 5")), 85.0);
    EXPECT_DOUBLE_EQ(evaluate_postfix(infix_to_postfix("((10 + 20)) * ((3 - 1))")), 60.0);
}

TEST(ShuntingYardTest, PreservesLeftAssociativityForEqualPrecedence) {
    EXPECT_EQ(infix_to_postfix("10 - 3 - 2"), (std::vector<std::string>{"10", "3", "-", "2", "-"}));
    EXPECT_DOUBLE_EQ(evaluate_postfix(infix_to_postfix("10 - 3 - 2")), 5.0);

    EXPECT_EQ(infix_to_postfix("24 / 4 / 2"), (std::vector<std::string>{"24", "4", "/", "2", "/"}));
    EXPECT_DOUBLE_EQ(evaluate_postfix(infix_to_postfix("24 / 4 / 2")), 3.0);

    EXPECT_DOUBLE_EQ(evaluate_postfix(infix_to_postfix("12 / 3 * 2 + 5 - 1")), 12.0);
}

TEST(ShuntingYardTest, HandlesTabsNewlinesVariablesDecimalsAndPowerCases) {
    // Regression: old code only skipped ' ' and treated '\t'/'\n' as precedence-0 operators popping '('.
    const auto rpn = infix_to_postfix("(\talpha\n+\t12.5) * 4");
    EXPECT_EQ(rpn, (std::vector<std::string>{"alpha", "12.5", "+", "4", "*"}));

    EXPECT_EQ(infix_to_postfix("var_1 + _x2 * 10"), (std::vector<std::string>{"var_1", "_x2", "10", "*", "+"}));
    EXPECT_DOUBLE_EQ(evaluate_postfix(infix_to_postfix(".5 + 2.")), 2.5);
    EXPECT_DOUBLE_EQ(evaluate_postfix(infix_to_postfix("42")), 42.0);
    EXPECT_TRUE(infix_to_postfix("").empty());
    EXPECT_TRUE(infix_to_postfix(" \t\r\n ").empty());

    EXPECT_DOUBLE_EQ(evaluate_postfix(infix_to_postfix("0 ^ 0")), 1.0);
    EXPECT_DOUBLE_EQ(evaluate_postfix(infix_to_postfix("0 ^ 3")), 0.0);
    EXPECT_DOUBLE_EQ(evaluate_postfix({"-2", "3", "^"}), -8.0);
    EXPECT_DOUBLE_EQ(evaluate_postfix(infix_to_postfix("4 ^ 0.5")), 2.0);
}

TEST(ShuntingYardTest, RejectsMismatchedParenthesesInvalidTokensAndMathErrors) {
    EXPECT_THROW((void)infix_to_postfix("(3 + 4"), std::invalid_argument);
    EXPECT_THROW((void)infix_to_postfix("3 + 4)"), std::invalid_argument);
    EXPECT_THROW((void)infix_to_postfix(")("), std::invalid_argument);
    EXPECT_THROW((void)infix_to_postfix("3 + 4))"), std::invalid_argument);
    EXPECT_THROW((void)infix_to_postfix("3 @ 4"), std::invalid_argument);
    EXPECT_THROW((void)infix_to_postfix("."), std::invalid_argument);
    EXPECT_THROW((void)infix_to_postfix("3 + ."), std::invalid_argument);
    EXPECT_THROW((void)infix_to_postfix("1.2.3 + 4"), std::invalid_argument);
    EXPECT_THROW((void)infix_to_postfix("1..2"), std::invalid_argument);

    EXPECT_THROW((void)evaluate_postfix({}), std::invalid_argument);
    EXPECT_THROW((void)evaluate_postfix({"+"}), std::invalid_argument);
    EXPECT_THROW((void)evaluate_postfix({"3", "+"}), std::invalid_argument);
    EXPECT_THROW((void)evaluate_postfix({"3", "4"}), std::invalid_argument);
    EXPECT_THROW((void)evaluate_postfix({"3", "4", "5", "+"}), std::invalid_argument);
    EXPECT_THROW((void)evaluate_postfix(infix_to_postfix("5 / 0")), std::invalid_argument);
    EXPECT_THROW((void)evaluate_postfix({"5", "-0.0", "/"}), std::invalid_argument);
    EXPECT_THROW((void)evaluate_postfix({"0", "-1", "^"}), std::invalid_argument);
    EXPECT_THROW((void)evaluate_postfix({"-2", "0.5", "^"}), std::invalid_argument);
    EXPECT_THROW((void)evaluate_postfix({"10", "1000", "^"}), std::invalid_argument);

    for (const char* bad : {"", "alpha", "(", "3a", " 3", "3 ", "0x10", "1_000", "inf", "nan", "1e500"}) {
        EXPECT_THROW((void)evaluate_postfix({bad}), std::invalid_argument);
    }
}

} // namespace
} // namespace algo::strings

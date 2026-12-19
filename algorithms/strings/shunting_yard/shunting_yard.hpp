#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algo::strings {

namespace detail {

[[nodiscard]] constexpr bool is_ascii_space(char c) noexcept {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

[[nodiscard]] constexpr bool is_ascii_digit(char c) noexcept {
    return c >= '0' && c <= '9';
}

[[nodiscard]] constexpr bool is_ident_start(char c) noexcept {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

[[nodiscard]] constexpr bool is_ident_char(char c) noexcept {
    return is_ident_start(c) || is_ascii_digit(c);
}

[[nodiscard]] constexpr int op_precedence(char op) noexcept {
    switch (op) {
        case '+':
        case '-': return 1;
        case '*':
        case '/': return 2;
        case '^': return 3;
        default:  return 0;
    }
}

[[nodiscard]] constexpr bool is_right_associative(char op) noexcept {
    return op == '^';
}

[[nodiscard]] constexpr bool is_operator(char c) noexcept {
    return op_precedence(c) > 0;
}

[[nodiscard]] inline double parse_number(const std::string& tok) {
    if (tok.empty() || is_ascii_space(tok.front()) || is_ascii_space(tok.back())) {
        throw std::invalid_argument("evaluate_postfix: invalid numeric token '" + tok + "'");
    }
    const std::size_t prefix_idx = (tok[0] == '+' || tok[0] == '-') ? 1 : 0;
    if (tok.size() - prefix_idx >= 2 && tok[prefix_idx] == '0' &&
        (tok[prefix_idx + 1] == 'x' || tok[prefix_idx + 1] == 'X')) {
        throw std::invalid_argument("evaluate_postfix: invalid numeric token '" + tok + "'");
    }

    std::size_t pos = 0;
    double val = 0.0;
    try {
        val = std::stod(tok, &pos);
    } catch (const std::out_of_range&) {
        throw std::invalid_argument("evaluate_postfix: numeric token out of range '" + tok + "'");
    }
    if (pos != tok.size() || !std::isfinite(val)) {
        throw std::invalid_argument("evaluate_postfix: invalid numeric token '" + tok + "'");
    }
    return val;
}

} // namespace detail

// Dijkstra's Shunting-Yard algorithm: converts an infix expression into Reverse Polish Notation (RPN).
// Handles multi-digit integers/decimals, variables, ASCII whitespace, operator precedence,
// right-associative '^', and throws std::invalid_argument on mismatched parentheses or invalid tokens.
[[nodiscard]] inline std::vector<std::string> infix_to_postfix(std::string_view expr) {
    std::vector<std::string> output;
    std::vector<char> ops;

    std::size_t i = 0;
    const std::size_t n = expr.size();

    while (i < n) {
        const char ch = expr[i];
        if (detail::is_ascii_space(ch)) {
            ++i;
            continue;
        }

        if (detail::is_ascii_digit(ch) || ch == '.') {
            const std::size_t start = i;
            bool seen_dot = (ch == '.');
            ++i;
            while (i < n) {
                if (detail::is_ascii_digit(expr[i])) {
                    ++i;
                } else if (expr[i] == '.') {
                    if (seen_dot) {
                        throw std::invalid_argument("infix_to_postfix: multiple decimal points in number");
                    }
                    seen_dot = true;
                    ++i;
                } else {
                    break;
                }
            }
            if (i - start == 1 && expr[start] == '.') {
                throw std::invalid_argument("infix_to_postfix: standalone '.' is not a valid number");
            }
            output.emplace_back(expr.substr(start, i - start));
            continue;
        }

        if (detail::is_ident_start(ch)) {
            const std::size_t start = i++;
            while (i < n && detail::is_ident_char(expr[i])) {
                ++i;
            }
            output.emplace_back(expr.substr(start, i - start));
            continue;
        }

        ++i;
        if (ch == '(') {
            ops.push_back(ch);
        } else if (ch == ')') {
            bool found_open = false;
            while (!ops.empty()) {
                const char top = ops.back();
                ops.pop_back();
                if (top == '(') {
                    found_open = true;
                    break;
                }
                output.emplace_back(1, top);
            }
            if (!found_open) {
                throw std::invalid_argument("infix_to_postfix: mismatched ')'");
            }
        } else if (detail::is_operator(ch)) {
            const int prec = detail::op_precedence(ch);
            const bool right_assoc = detail::is_right_associative(ch);
            while (!ops.empty() && ops.back() != '(') {
                const int top_prec = detail::op_precedence(ops.back());
                if (top_prec > prec || (top_prec == prec && !right_assoc)) {
                    output.emplace_back(1, ops.back());
                    ops.pop_back();
                } else {
                    break;
                }
            }
            ops.push_back(ch);
        } else {
            throw std::invalid_argument(std::string("infix_to_postfix: invalid token '") + ch + "'");
        }
    }

    while (!ops.empty()) {
        if (ops.back() == '(') {
            throw std::invalid_argument("infix_to_postfix: mismatched '('");
        }
        output.emplace_back(1, ops.back());
        ops.pop_back();
    }

    return output;
}

// Evaluates a numeric Reverse Polish Notation (postfix) token sequence produced by infix_to_postfix().
[[nodiscard]] inline double evaluate_postfix(const std::vector<std::string>& tokens) {
    std::vector<double> st;
    for (const auto& tok : tokens) {
        if (tok.size() == 1 && detail::is_operator(tok[0])) {
            if (st.size() < 2) {
                throw std::invalid_argument("evaluate_postfix: insufficient operands");
            }
            const double b = st.back();
            st.pop_back();
            const double a = st.back();
            st.pop_back();
            switch (tok[0]) {
                case '+': st.push_back(a + b); break;
                case '-': st.push_back(a - b); break;
                case '*': st.push_back(a * b); break;
                case '/':
                    if (b == 0.0) {
                        throw std::invalid_argument("evaluate_postfix: division by zero");
                    }
                    st.push_back(a / b);
                    break;
                case '^':
                    if (a == 0.0 && b < 0.0) {
                        throw std::invalid_argument("evaluate_postfix: zero raised to negative power");
                    }
                    if (a < 0.0 && (!std::isfinite(b) || std::floor(b) != b)) {
                        throw std::invalid_argument("evaluate_postfix: negative base raised to non-integer exponent");
                    }
                    {
                        const double res = std::pow(a, b);
                        if (!std::isfinite(res)) {
                            throw std::invalid_argument("evaluate_postfix: exponentiation overflow");
                        }
                        st.push_back(res);
                    }
                    break;
                default: break;
            }
        } else {
            st.push_back(detail::parse_number(tok));
        }
    }
    if (st.size() != 1) {
        throw std::invalid_argument("evaluate_postfix: malformed expression");
    }
    return st.back();
}

} // namespace algo::strings

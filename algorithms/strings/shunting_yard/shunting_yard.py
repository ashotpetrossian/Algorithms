"""Dijkstra's Shunting-Yard Algorithm (infix -> postfix RPN conversion & evaluation)."""

from __future__ import annotations

import math

_PRECEDENCE = {"+": 1, "-": 1, "*": 2, "/": 2, "^": 3}
_RIGHT_ASSOC = {"^"}


def _is_ascii_space(ch: str) -> bool:
    return ch in " \t\n\r\f\v"


def _is_ascii_digit(ch: str) -> bool:
    return "0" <= ch <= "9"


def _is_ident_start(ch: str) -> bool:
    return ("a" <= ch <= "z") or ("A" <= ch <= "Z") or ch == "_"


def _is_ident_char(ch: str) -> bool:
    return _is_ident_start(ch) or _is_ascii_digit(ch)


def _parse_number(tok: str) -> float:
    if not tok or _is_ascii_space(tok[0]) or _is_ascii_space(tok[-1]) or "_" in tok or tok != tok.strip():
        raise ValueError(f"evaluate_postfix: invalid numeric token {tok!r}")
    try:
        val = float(tok)
    except ValueError as exc:
        raise ValueError(f"evaluate_postfix: invalid numeric token {tok!r}") from exc
    if not math.isfinite(val):
        raise ValueError(f"evaluate_postfix: invalid numeric token {tok!r}")
    return val


def infix_to_postfix(expr: str) -> list[str]:
    """Convert an infix arithmetic expression to a Reverse Polish Notation token list."""
    output: list[str] = []
    ops: list[str] = []
    i = 0
    n = len(expr)

    while i < n:
        ch = expr[i]
        if _is_ascii_space(ch):
            i += 1
            continue

        if _is_ascii_digit(ch) or ch == ".":
            start = i
            seen_dot = ch == "."
            i += 1
            while i < n:
                if _is_ascii_digit(expr[i]):
                    i += 1
                elif expr[i] == ".":
                    if seen_dot:
                        raise ValueError("infix_to_postfix: multiple decimal points in number")
                    seen_dot = True
                    i += 1
                else:
                    break
            if i - start == 1 and expr[start] == ".":
                raise ValueError("infix_to_postfix: standalone '.' is invalid")
            output.append(expr[start:i])
            continue

        if _is_ident_start(ch):
            start = i
            i += 1
            while i < n and _is_ident_char(expr[i]):
                i += 1
            output.append(expr[start:i])
            continue

        i += 1
        if ch == "(":
            ops.append(ch)
        elif ch == ")":
            found_open = False
            while ops:
                top = ops.pop()
                if top == "(":
                    found_open = True
                    break
                output.append(top)
            if not found_open:
                raise ValueError("infix_to_postfix: mismatched ')'")
        elif ch in _PRECEDENCE:
            prec = _PRECEDENCE[ch]
            right_assoc = ch in _RIGHT_ASSOC
            while ops and ops[-1] != "(":
                top_prec = _PRECEDENCE[ops[-1]]
                if top_prec > prec or (top_prec == prec and not right_assoc):
                    output.append(ops.pop())
                else:
                    break
            ops.append(ch)
        else:
            raise ValueError(f"infix_to_postfix: invalid token {ch!r}")

    while ops:
        if ops[-1] == "(":
            raise ValueError("infix_to_postfix: mismatched '('")
        output.append(ops.pop())

    return output


def evaluate_postfix(tokens: list[str]) -> float:
    """Evaluate a numeric RPN token list."""
    stack: list[float] = []
    for tok in tokens:
        if len(tok) == 1 and tok in _PRECEDENCE:
            if len(stack) < 2:
                raise ValueError("evaluate_postfix: insufficient operands")
            b = stack.pop()
            a = stack.pop()
            if tok == "+":
                stack.append(a + b)
            elif tok == "-":
                stack.append(a - b)
            elif tok == "*":
                stack.append(a * b)
            elif tok == "/":
                if b == 0.0:
                    raise ValueError("evaluate_postfix: division by zero")
                stack.append(a / b)
            elif tok == "^":
                if a == 0.0 and b < 0.0:
                    raise ValueError("evaluate_postfix: zero raised to negative power")
                if a < 0.0 and (not math.isfinite(b) or math.floor(b) != b):
                    raise ValueError("evaluate_postfix: negative base raised to non-integer exponent")
                try:
                    res = float(a ** b)
                except OverflowError as exc:
                    raise ValueError("evaluate_postfix: exponentiation overflow") from exc
                if not math.isfinite(res):
                    raise ValueError("evaluate_postfix: exponentiation overflow")
                stack.append(res)
        else:
            stack.append(_parse_number(tok))
    if len(stack) != 1:
        raise ValueError("evaluate_postfix: malformed expression")
    return stack[0]

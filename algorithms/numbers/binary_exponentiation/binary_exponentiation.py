"""Binary Exponentiation (Exponentiation by Squaring) in O(log exp) time."""

from __future__ import annotations


def mod_pow(base: int, exp: int, mod: int) -> int:
    """Compute (base ** exp) % mod iteratively in O(log exp) time."""
    if mod <= 0:
        raise ValueError("mod_pow: modulus must be positive")
    if exp < 0:
        raise ValueError("mod_pow: exponent must be non-negative")
    if mod == 1:
        return 0

    result = 1
    cur = base % mod
    e = exp
    while e > 0:
        if e & 1:
            result = (result * cur) % mod
        if e > 1:
            cur = (cur * cur) % mod
        e >>= 1
    return result


def int_pow(base: int, exp: int) -> int:
    """Compute base ** exp iteratively in O(log exp) time."""
    if exp < 0:
        raise ValueError("int_pow: exponent must be non-negative")
    result = 1
    cur = base
    e = exp
    while e > 0:
        if e & 1:
            result *= cur
        if e > 1:
            cur *= cur
        e >>= 1
    return result

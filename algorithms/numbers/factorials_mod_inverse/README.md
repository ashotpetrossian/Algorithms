# Precomputed Factorials & Modular Inverse Factorials

Precomputes $0!, 1!, \dots, N!$ and their modular inverses $(0!)^{-1}, \dots, (N!)^{-1} \pmod p$ in **$O(N + \log p)$** operations so every $\binom{n}{r} \bmod p$ and $P(n, r) \bmod p$ query runs in **$O(1)$**.

![Precomputed factorials and inverse factorials animation](animation.svg)

---

## Core Idea

Computing $(i!)^{-1} \bmod p$ independently for each $i$ via modular exponentiation would cost $O(N \log p)$. Instead, we pay the $\log p$ cost **once** at the top:

1. **Forward pass ($O(N)$):** Compute `fact[0] = 1` and `fact[i] = fact[i - 1] * i mod p` for $i = 1, \dots, N$.
2. **Single Fermat inverse ($O(\log p)$):** Compute **only one** modular inverse at $N$: `inv_fact[N] = fact[N]^(p - 2) mod p`.
3. **Backward pass ($O(N)$):** Sweep downward using `inv_fact[i - 1] = inv_fact[i] * i mod p` for $i = N, \dots, 1$.

---

## Proof of Correctness

Let $p \ge 2$ be prime and require $0 \le N < p$. (If $N \ge p$, then $p \mid N!$, so $N! \equiv 0 \pmod p$ has no multiplicative inverse.)

1. **Coprimality:** Since $p$ is prime and $1 \le i \le N < p$, $\gcd(i, p) = 1$ for every factor, so $\gcd(N!, p) = 1$.
2. **Top inverse (Fermat's Little Theorem):** For $p$ prime and $p \nmid N!$,
   $$(N!)^{p-1} \equiv 1 \pmod p \implies N! \cdot (N!)^{p-2} \equiv 1 \pmod p.$$
   Hence $\text{inv\_fact}[N] = (N!)^{p-2} \bmod p$ is the unique inverse $(N!)^{-1} \bmod p$ (including $p = 2$, where $N \le 1$, $N! = 1$, and $1^0 \equiv 1 \pmod 2$).
3. **Backward induction:** Assume $\text{inv\_fact}[i] \equiv (i!)^{-1} \pmod p$ for some $1 \le i \le N$. Multiplying by $i$ gives:
   $$\text{inv\_fact}[i - 1] \equiv (i!)^{-1} \cdot i \equiv \bigl(i \cdot (i - 1)!\bigr)^{-1} \cdot i \equiv ((i - 1)!)^{-1} \pmod p.$$
   By downward induction from $i = N$ to $i = 1$, every entry $\text{inv\_fact}[k]$ equals $(k!)^{-1} \bmod p$.
4. **Constant-time queries:** For $0 \le r \le n \le N$:
   $$\binom{n}{r} \equiv \text{fact}[n] \cdot \text{inv\_fact}[r] \cdot \text{inv\_fact}[n - r] \pmod p, \qquad P(n, r) \equiv \text{fact}[n] \cdot \text{inv\_fact}[n - r] \pmod p.$$
   When $r > n$ (or $r < 0$ in Python), both queries return $0$.

---

## Complexity

| Operation | Time (arithmetic ops) | Space |
| :--- | :--- | :--- |
| **Precomputation** (`ModCombinatorics`) | $O(N + \log p)$ | $O(N)$ |
| **`nCr(n, r)` / `nPr(n, r)` / `factorial(n)` / `inv_factorial(n)`** | $O(1)$ | $O(1)$ |

> Primality validation uses deterministic Miller-Rabin over the first 12 prime bases (exact for all $p < 3.317 \times 10^{24}$, including every 64-bit integer) in $O(\log p)$ modular multiplications, matching the Fermat step.

---

## Edge Cases & Error Handling

- **Invalid modulus or domain:** Non-prime $p < 2$ or composite $p$, or $N \ge p$ (or $N < 0$ in Python), throws `std::invalid_argument` (C++) / raises `ValueError` (Python).
- **Out-of-range query:** Querying $n > N$ (or $n < 0$ in Python) throws `std::out_of_range` (C++) / raises `IndexError` (Python), even if $r > n$.
- **Empty selection:** $r > n$ (or $r < 0$ in Python) with valid $0 \le n \le N$ returns `0`; `nCr(0, 0) == 1` and `nPr(0, 0) == 1`.

---

## Usage Guidance

**C++23 ([`factorials_mod_inverse.hpp`](factorials_mod_inverse.hpp)):**
```cpp
#include "algorithms/numbers/factorials_mod_inverse/factorials_mod_inverse.hpp"

algo::numbers::ModCombinatorics comb(1000, 1'000'000'007);
auto ways = comb.nCr(100, 50);
auto perms = comb.nPr(100, 3);
```

**Python 3 ([`factorials_mod_inverse.py`](factorials_mod_inverse.py)):**
```python
from factorials_mod_inverse import ModCombinatorics

comb = ModCombinatorics(1000, 1_000_000_007)
ways = comb.ncr(100, 50)
perms = comb.npr(100, 3)
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R FactorialsModInverse --output-on-failure
python -m unittest discover -s algorithms/numbers/factorials_mod_inverse
```

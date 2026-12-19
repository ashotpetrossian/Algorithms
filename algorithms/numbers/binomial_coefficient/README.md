# Binomial Coefficient $\binom{n}{k}$

Computes the exact binomial coefficient $\binom{n}{k} = \frac{n!}{k!(n-k)!}$ in $k' = \min(k, n - k)$ multiplicative steps ($O(k' \log k')$ arithmetic operations with GCD cancellation) and $O(1)$ auxiliary space, without computing intermediate factorials.

![Binomial coefficient animation](animation.svg)

---

## Core Idea

1. **Symmetry reduction:** Since $\binom{n}{k} = \binom{n}{n-k}$, set $k' = \min(k, n - k)$ to minimize loop iterations ($k' \le \lfloor n/2 \rfloor$).
2. **Multiplicative recurrence:** Accumulate $\prod_{i=1}^{k'} \frac{n - k' + i}{i}$ starting from `res = 1`.
3. **Two-step GCD pre-cancellation:** Before multiplying `res` by `num`, divide out $g_1 = \gcd(\text{num}, \text{den})$ and then $g_2 = \gcd(\text{res}, \text{den}/g_1)$. This reduces `den` to `1` *before* multiplication, preventing avoidable intermediate overflow even on $\binom{66}{33}$ and $\binom{67}{33}$.
4. **Domain & overflow rules:**
   - $n < 0$: throws `std::invalid_argument` (C++) / raises `ValueError` (Python).
   - $k < 0$ or $k > n$: returns `0`.
   - Exact result exceeding $2^{64} - 1$: C++ throws `std::overflow_error`; Python computes exact arbitrary-precision integers.

---

## Proof of Correctness

**Invariant:** After step $i \in \{0, \dots, k'\}$, $\text{res}_i = \binom{n - k' + i}{i} \in \mathbb{Z}$.

- **Base case ($i = 0$):** $\text{res}_0 = 1 = \binom{n - k'}{0}$.
- **Inductive step:** Assume $\text{res}_{i-1} = \binom{n - k' + i - 1}{i - 1} \in \mathbb{Z}$. Then:
  $$\text{res}_i = \text{res}_{i-1} \cdot \frac{n - k' + i}{i} = \frac{(n - k' + i - 1)!}{(i-1)!(n - k')!} \cdot \frac{n - k' + i}{i} = \binom{n - k' + i}{i} \in \mathbb{Z}$$
- **Complete cancellation:** Because $\text{res}_{i-1} \cdot \text{num}$ is divisible by $\text{den} = i$ and $\gcd(\text{num}/g_1, \text{den}/g_1) = 1$, Euclid's lemma implies $\text{den}/g_1$ divides $\text{res}_{i-1}$. Hence $g_2 = \gcd(\text{res}_{i-1}, \text{den}/g_1) = \text{den}/g_1$, leaving a denominator of $1$ before multiplication.
- **No intermediate overshoot:** Because $k' \le \lfloor n / 2 \rfloor$, we have $n - k' \ge i$ for every $1 \le i \le k'$, so $\frac{n - k' + i}{i} \ge 1$. Thus $\text{res}_0 \le \text{res}_1 \le \dots \le \text{res}_{k'} = \binom{n}{k}$, guaranteeing that if $\binom{n}{k}$ fits in `uint64_t`, no intermediate product can overflow `uint64_t`.

---

## Complexity

Let $k' = \min(k, n - k)$.

| Metric | Bound |
| :--- | :--- |
| **Time Complexity** | $O(k' \log k')$ arithmetic operations ($k'$ steps, each taking $O(\log i)$ steps for GCD) |
| **Space Complexity** | $O(1)$ auxiliary space (fixed-width `uint64_t` in C++; $O(1)$ auxiliary variables in Python) |

---

## Usage Guidance

**C++23 ([`binomial_coefficient.hpp`](binomial_coefficient.hpp)):**
```cpp
#include "algorithms/numbers/binomial_coefficient/binomial_coefficient.hpp"

auto c = algo::numbers::binomial(62, 31); // 465428353255261088ULL
```

**Python 3 ([`binomial_coefficient.py`](binomial_coefficient.py)):**
```python
from binomial_coefficient import binomial

c = binomial(62, 31)  # 465428353255261088
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R BinomialCoefficient --output-on-failure
python -m unittest discover -s algorithms/numbers/binomial_coefficient
```

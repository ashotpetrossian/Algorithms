# Euclidean Algorithm (GCD, LCM & Extended GCD)

Computes the Greatest Common Divisor $\gcd(a, b)$, Least Common Multiple $\operatorname{lcm}(a, b)$, and Bézout coefficients $(x, y)$ satisfying $ax + by = \gcd(a, b)$ in $O(\log \min(|a|, |b|))$ time and $O(1)$ space.

![Euclidean GCD animation](animation.svg)

---

## Core Idea

Geometrically, $\gcd(a, b)$ is the side length of the **largest square tile** that evenly covers an $|a| \times |b|$ rectangle. Repeatedly carving out $|b| \times |b|$ squares replaces $(a, b)$ with $(b, a \bmod b)$ while preserving the exact set of common divisors, until $b = 0$ and $\gcd(a, 0) = |a|$.

---

## Proof of Correctness & Runtime

1. **Divisor Invariance:** For $b \neq 0$, write $a = q b + r$ where $r = a \bmod b$.
   - If $d \mid a$ and $d \mid b$, then $d \mid (a - q b) = r$, so $d$ divides both $b$ and $r$.
   - Conversely, if $d \mid b$ and $d \mid r$, then $d \mid (q b + r) = a$, so $d$ divides both $a$ and $b$.
   - Thus $(a, b)$ and $(b, r)$ share the exact same set of common divisors, giving $\gcd(a, b) = \gcd(b, a \bmod b)$ down to the base case $\gcd(a, 0) = |a|$.
2. **Bézout Invariant (Extended GCD):** Starting from $(r_{\text{old}}, r) = (a, b)$, $(s_{\text{old}}, s) = (1, 0)$, and $(t_{\text{old}}, t) = (0, 1)$, updating $(r_{\text{old}}, r) \leftarrow (r, r_{\text{old}} - q r)$ alongside the same recurrence for $s$ and $t$ preserves $a s + b t = r$ and $a s_{\text{old}} + b t_{\text{old}} = r_{\text{old}}$ at every step. When $r = 0$, negating $(r_{\text{old}}, s_{\text{old}}, t_{\text{old}})$ if $r_{\text{old}} < 0$ yields $g = |r_{\text{old}}| = \gcd(a, b) = a x + b y$.
3. **Overflow-Safe LCM:** When $a \neq 0$ and $b \neq 0$, dividing before multiplying, $\operatorname{lcm}(a, b) = (|a| / \gcd(a, b)) \cdot |b|$, prevents premature intermediate overflow; if either input is $0$, $\operatorname{lcm}(a, b) = 0$.
4. **Logarithmic Time (Lamé's Theorem):** In any step with $a \ge b > 0$, $r = a \bmod b < a / 2$ (if $b \le a/2$ then $r < b \le a/2$; if $b > a/2$ then $r = a - b < a/2$). After one more step $(b, r) \to (r, b \bmod r)$, the larger operand is strictly less than $a / 2$. Hence the operands halve at least every two iterations—with consecutive Fibonacci numbers realizing the worst case—yielding $O(\log \min(|a|, |b|))$ steps.

---

## Complexity & Edge-Case Contracts

| Metric | Bound |
| :--- | :--- |
| **Time Complexity** | $O(\log \min(\lvert a \rvert, \lvert b \rvert))$ |
| **Space Complexity** | $O(1)$ |

- **`gcd(a, b)`:** Handles $0$ ($\gcd(0, 0) = 0$) and negative inputs; C++ computes $|v|$ via `uint64_t` arithmetic so `INT64_MIN` incurs zero signed-overflow UB.
- **`lcm(a, b)`:** Returns `0` if either input is `0`. C++ throws `std::overflow_error` if the exact result exceeds `UINT64_MAX`; Python returns an arbitrary-precision `int`.
- **`extended_gcd(a, b)`:** Returns `(g, x, y)` with `g >= 0` and identical Bézout coefficients across C++ and Python. C++ throws `std::invalid_argument` if either input is `INT64_MIN` (since $2^{63}$ overflows `int64_t`).

---

## Usage Guidance

**C++23 ([`gcd_euclidean.hpp`](gcd_euclidean.hpp)):**
```cpp
#include "algorithms/numbers/gcd_euclidean/gcd_euclidean.hpp"

constexpr auto g = algo::numbers::gcd(48, 18);           // 6
constexpr auto m = algo::numbers::lcm(48, 18);           // 144
constexpr auto b = algo::numbers::extended_gcd(48, 18);  // g=6, x=-1, y=3
```

**Python 3 ([`gcd_euclidean.py`](gcd_euclidean.py)):**
```python
from gcd_euclidean import extended_gcd, gcd, lcm

g = gcd(48, 18)             # 6
m = lcm(48, 18)             # 144
res = extended_gcd(48, 18)  # ExtendedGcdResult(g=6, x=-1, y=3)
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R GcdEuclidean --output-on-failure
python -m unittest discover -s algorithms/numbers/gcd_euclidean
```

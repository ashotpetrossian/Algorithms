# Binary Exponentiation (Exponentiation by Squaring)

Computes $a^e \bmod m$ (and integer $a^e$) in $O(\log e)$ multiplications instead of $O(e)$.

![Binary exponentiation animation](animation.svg)

---

## Core Idea

Write the non-negative exponent $e$ in binary:

$$e = \sum_{k=0}^{\lfloor \log_2 e \rfloor} b_k 2^k, \qquad b_k \in \{0, 1\}$$

Then:

$$a^e = \prod_{k : b_k = 1} a^{2^k}$$

Instead of multiplying by $a$ one step at a time, we repeatedly **square** the running base ($a^1 \to a^2 \to a^4 \to a^8 \dots$) and multiply into `res` only when the current least-significant bit of `e` is `1`.

For example, $13 = 1101_2 = 8 + 4 + 1$, so $3^{13} = 3^8 \cdot 3^4 \cdot 3^1 = 6561 \cdot 81 \cdot 3 \equiv 23 \pmod{100}$ takes just **4 loop iterations** and **6 total multiplications** instead of 13.

---

## Proof of Correctness

For $m = 1$, `mod_pow` returns `0` immediately, which satisfies $a^e \equiv 0 \pmod 1$. For $m > 1$, let $e_0 \ge 0$ be the initial exponent.

**Loop invariant:** At the start of each iteration with state `(res, cur, uexp)`:

$$\text{res} \cdot \text{cur}^{\text{uexp}} \equiv a^{e_0} \pmod m$$

1. **Initialization:** `res = 1`, `cur = ((a mod m) + m) mod m`, `uexp = e_0`, so $1 \cdot \text{cur}^{e_0} \equiv a^{e_0} \pmod m$.
2. **Maintenance:**
   - If `uexp` is **even** (`uexp = 2k`): `res' = res`, `cur' = cur^2 mod m`, and `uexp' = k`. Then:
     $$\text{res}' \cdot (\text{cur}')^{\text{uexp}'} \equiv \text{res} \cdot (\text{cur}^2)^k = \text{res} \cdot \text{cur}^{2k} \pmod m$$
   - If `uexp` is **odd** (`uexp = 2k + 1`): `res' = (res * cur) mod m`, `cur' = cur^2 mod m` (skipped on the final `uexp == 1` step), and `uexp' = k`. Then:
     $$\text{res}' \cdot (\text{cur}')^{\text{uexp}'} \equiv (\text{res} \cdot \text{cur}) \cdot (\text{cur}^2)^k = \text{res} \cdot \text{cur}^{2k+1} \pmod m$$
3. **Termination:** `uexp` shifts right by 1 bit per iteration, reaching `0` in $\lfloor \log_2 e_0 \rfloor + 1$ steps for $e_0 > 0$ (or $0$ steps for $e_0 = 0$). At `uexp == 0`, with $x^0 = 1$, the invariant yields $\text{res} \cdot 1 = \text{res} \equiv a^{e_0} \pmod m$.

---

## Complexity & Safety Notes

| Metric | Bound | Notes |
| :--- | :--- | :--- |
| **Time Complexity** | $O(\log e)$ multiplications | $O(\log e)$ arithmetic ops with `__int128`; $O(\log e \log m)$ on platforms using fallback `mul_mod` |
| **Space Complexity** | $O(1)$ | Purely iterative; zero recursion stack or extra buffers |

- **Overflow-free C++:** `mul_mod` uses `__extension__ unsigned __int128` on GCC/Clang (`__SIZEOF_INT128__`) and overflow-safe Russian peasant modular addition on MSVC/other targets, supporting `std::int64_t` moduli up to $2^{63} - 1$ (and `std::uint64_t` moduli up to $2^{64} - 1$ in `mul_mod`).
- **Edge cases handled:** `mod == 1` returns `0`; `0^0` evaluates to `1` (`mod > 1` and `int_pow`); negative bases in `mod_pow` are normalized into $[0, m)$; non-positive `mod` or negative `exp` throws `std::invalid_argument` (C++) / `ValueError` (Python).

---

## Usage Guidance

**C++23 ([`binary_exponentiation.hpp`](binary_exponentiation.hpp)):**
```cpp
#include "algorithms/numbers/binary_exponentiation/binary_exponentiation.hpp"

auto a = algo::numbers::mod_pow(3, 13, 100);           // 23
auto b = algo::numbers::mod_pow(3, 13, 1'000'000'007); // 1594323
auto c = algo::numbers::int_pow(3, 13);                // 1594323
auto d = algo::numbers::mul_mod(1ULL << 62, 7ULL, 1'000'000'007ULL);
```

**Python 3 ([`binary_exponentiation.py`](binary_exponentiation.py)):**
```python
from binary_exponentiation import int_pow, mod_pow

a = mod_pow(3, 13, 100)            # 23
b = mod_pow(3, 13, 1_000_000_007)  # 1594323
c = int_pow(3, 13)                 # 1594323
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R BinaryExponentiation --output-on-failure
python -m unittest discover -s algorithms/numbers/binary_exponentiation
```

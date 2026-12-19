# Prime Factorization (Trial Division)

Decomposes any integer $n \ge 2$ into its unique sorted product of prime powers $n = p_1^{e_1} p_2^{e_2} \cdots p_k^{e_k}$ in $O(\sqrt{n})$ worst-case time, alongside a deterministic $6k \pm 1$ `is_prime` check.

![Prime factorization animation](animation.svg)

---

## Core Idea

1. Strip all factors of $2$ first so every remaining divisor must be odd (cutting candidate checks in half).
2. Test odd candidate divisors $d = 3, 5, 7, \dots$ while $d \le \lfloor n / d \rfloor$ (overflow-safe equivalent of $d^2 \le n$). Whenever $d \mid n$, divide out all powers of $d$ so $n$ shrinks immediately.
3. If the remaining $n > 1$ when the loop terminates ($d > \lfloor n / d \rfloor$), that leftover $n$ is guaranteed to be prime.

---

## Proof of Correctness

1. **Every extracted divisor $d$ is prime:** Suppose for contradiction a composite $d$ divides the current $n$, and let $p$ be its smallest prime factor ($1 < p < d$). Since $p \mid d \mid n$ and $p < d$, the algorithm would already have stripped all factors of $p$ in an earlier step, making $p \nmid n$ — a contradiction.
2. **Completeness at $d > \sqrt{n}$:** Suppose the remaining $n > 1$ is composite, so $n = a b$ with $1 < a \le b$. Then $a^2 \le a b = n \implies a \le \sqrt{n}$. Hence $n$ must have a prime divisor $p \le a \le \sqrt{n}$, which the loop would already have removed before terminating. Therefore any remaining $n > 1$ is prime.
3. **Uniqueness & Sorted Order:** Divisors are extracted in strictly increasing order ($2, 3, 5, \dots$), and the Fundamental Theorem of Arithmetic guarantees the factorization is unique.

---

## Complexity

| Metric | Bound |
| :--- | :--- |
| **Time Complexity** | $O(\sqrt{n})$ worst case (when $n$ is prime or $p^2$); $O(\log n)$ best case (powers of $2$) |
| **Space Complexity** | $O(\log n)$ output size (at most $\lfloor \log_2 n \rfloor$ prime factors); $O(1)$ auxiliary working space |

---

## Usage Guidance

**C++23 ([`prime_factorization.hpp`](prime_factorization.hpp)):**
```cpp
#include "algorithms/numbers/prime_factorization/prime_factorization.hpp"

auto factors = algo::numbers::prime_factorize(360); // {{2, 3}, {3, 2}, {5, 1}}
bool prime = algo::numbers::is_prime(997);          // true
```

**Python 3 ([`prime_factorization.py`](prime_factorization.py)):**
```python
from prime_factorization import is_prime, prime_factorize

factors = prime_factorize(360)  # [PrimeFactor(2, 3), PrimeFactor(3, 2), PrimeFactor(5, 1)]
prime = is_prime(997)           # True
```
*Note: `prime_factorize` returns an empty list/vector for $n \in \{0, 1\}$, and raises `ValueError` in Python for $n < 0$.*

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R PrimeFactorization --output-on-failure
python -m unittest discover -s algorithms/numbers/prime_factorization
```

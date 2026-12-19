# Sieve of Eratosthenes

Finds all prime numbers up to $n$ in $O(n \log \log n)$ time using an odd-stride sieve starting each prime $p$ at $p^2$.

![Sieve of Eratosthenes animation](animation.svg)

---

## Core Intuition

1. Create a boolean table `is_prime[0..n]` initialized to `true`, then mark `0` and `1` as non-prime (`false`).
2. Mark all even numbers $\ge 4$ as composite while keeping `2` prime.
3. For each odd candidate $p = 3, 5, 7, \dots$ while $p \le \lfloor\sqrt{n}\rfloor$:
   - If `is_prime[p]` is still `true`, then $p$ is prime.
   - Cross out its odd multiples starting at **$p^2$** with stride **$2p$**: $p^2, p^2 + 2p, p^2 + 4p, \dots \le n$.
4. Every remaining `true` entry in `is_prime[2..n]` is prime.

---

## Proof of Correctness

**Loop Invariant:** Before examining odd candidate $p$, every composite integer $m \le n$ with a prime factor $q < p$ is marked `false`, and no prime has ever been marked `false`.

- **Base case ($p = 3$):** `0` and `1` are marked `false`, `2` stays `true`, and all even integers $\ge 4$ (every composite with smallest prime factor $q = 2 < 3$) are marked `false`.
- **Unmarked implies prime:** If $p$ itself is still `true`, it cannot have any prime factor $q < p$; therefore $p$ is prime.
- **Starting at $p^2$ is sufficient:** Any smaller multiple $k \cdot p$ ($2 \le k < p$) has a prime factor $q \le k < p$, so it was already marked `false` during an earlier pass.
- **Odd stride $2p$ is sufficient:** Since $p$ is odd, $p^2$ is odd, and every skipped intermediate value $p^2 + (2m + 1)p$ is even and already marked by $p = 2$.
- **Termination at $p \le \lfloor\sqrt{n}\rfloor$:** Every composite integer $m \le n$ has at least one prime factor $q \le \sqrt{m} \le \sqrt{n}$. Once all primes $q \le \sqrt{n}$ have been processed, every composite $\le n$ is marked `false`, leaving exactly the primes $\le n$ marked `true`.

---

## Complexity Analysis

By Mertens' second theorem ($\sum_{p \le x} \frac{1}{p} = \ln \ln x + M + o(1)$), the total number of table writes across all primes $p \le \sqrt{n}$ is:

$$\frac{n}{2} + \sum_{\substack{3 \le p \le \sqrt{n} \\ p \text{ prime}}} \frac{n}{2p} = O\!\left(n \sum_{p \le \sqrt{n}} \frac{1}{p}\right) = O(n \log \log n)$$

| Metric | C++23 (`std::vector<bool>`) | Python 3 (`list[bool]`) |
| :--- | :--- | :--- |
| **Time Complexity** | $O(n \log \log n)$ | $O(n \log \log n)$ |
| **Space (`sieve_is_prime`)** | $O(n)$ bits | $O(n)$ booleans |
| **Space (`primes_up_to`)** | $O(n)$ bits + $O(n / \ln n)$ words | $O(n)$ |

### Edge Cases & Safety
- `limit = 0` or `limit = 1`: `sieve_is_prime` returns `{false}` / `{false, false}` and `primes_up_to` returns an empty list.
- **C++ overflow protection:** Rejects `limit == std::numeric_limits<std::size_t>::max()` with `std::overflow_error`, uses `i <= limit / i` to avoid `i * i` overflow, and guards `j += step` increments near `SIZE_MAX`.
- **Python validation:** Rejects non-integers (including `bool`) with `TypeError` and negative limits with `ValueError`.

---

## Usage

**C++23 ([`sieve_of_eratosthenes.hpp`](sieve_of_eratosthenes.hpp)):**
```cpp
#include "algorithms/numbers/sieve_of_eratosthenes/sieve_of_eratosthenes.hpp"

auto table = algo::numbers::sieve_is_prime(30); // table[29] == true, table[25] == false
auto primes = algo::numbers::primes_up_to(100); // {2, 3, 5, ..., 97} (25 primes)
```

**Python 3 ([`sieve_of_eratosthenes.py`](sieve_of_eratosthenes.py)):**
```python
from sieve_of_eratosthenes import primes_up_to, sieve_is_prime

table = sieve_is_prime(30)   # table[29] is True, table[25] is False
primes = primes_up_to(100)   # [2, 3, 5, ..., 97] (25 primes)
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R SieveOfEratosthenes --output-on-failure
python -m unittest discover -s algorithms/numbers/sieve_of_eratosthenes
```

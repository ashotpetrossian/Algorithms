# Z-Algorithm (Linear-Time Prefix Matching)

Computes the **Z-array** (`z[i]` = length of the longest common prefix between `s` and `s[i..]`, with `z[0] = 0`) in **$O(n)$** time, and performs **delimiter-free** pattern search in **$O(n + m)$** time and **$O(m)$** auxiliary space.

![Z-algorithm animation](animation.svg)

---

## Core Idea

Maintain the rightmost **Z-box** `[l, r)` — a previously matched substring `s[l..r-1] == s[0..r-l-1]` with maximum `r`.
- **Outside the Z-box ($i \ge r$):** Compare `s[0..]` against `s[i..]` explicitly starting from `k = 0`, then update `[l, r) = [i, i + z[i])` if `z[i] > 0`.
- **Inside the Z-box ($i < r$):** Because `s[l..r-1]` is an exact copy of `s[0..r-l-1]`, the suffix starting at `i` aligns with `i - l` in the prefix. We initialize `z[i] = min(r - i, z[i - l])` in **$O(1)$** and only compare explicitly if `i + z[i]` reaches `r`.

---

## Proof of Correctness & Linear Time

1. **Invariant:** At the start of iteration `i`, `[l, r)` satisfies `l < i` and `s[l..r-1] == s[0..r-l-1]` (trivially true when `l = r = 0`).
2. **Correctness:**
   - If $i \ge r$, `k` starts at `0` and the `while` loop advances until mismatch or `i + k == n`, directly finding `z[i]`.
   - If $i < r$, shifting by `-l` maps `s[i..r-1]` to the identical substring `s[i-l..r-l-1]`:
     - **Case 1 ($z[i - l] < r - i$):** The mismatch at offset `d = z[i - l]` lies strictly inside `[l, r)` (since `i + d < r`). Thus `s[i..i+d-1] == s[0..d-1]` and `s[i+d] == s[i-l+d] != s[d]`, so `z[i] = z[i - l]` is already exact and the `while` loop stops on its first comparison.
     - **Case 2 ($z[i - l] \ge r - i$):** At least `r - i` characters match (`s[i..r-1] == s[0..r-i-1]`), so starting at `k = r - i` is valid and we only compare characters at index `>= r`.
3. **Linear Time ($O(n)$):** Each **successful** character comparison increments `k`, pushing `i + k` strictly past `r` whenever `k` advances past the Z-box; `r` immediately updates to `i + k`. Since `r` starts at `0`, never decreases, and satisfies $r \le n$, there are at most $n$ successful comparisons across all iterations. Each iteration performs at most one failing comparison to exit the `while` loop, giving at most $2n = O(n)$ character comparisons total.
4. **Delimiter-Free Search:** Rather than concatenating `pattern + '$' + text` (which breaks whenever the input contains `'$'`), `z_search` precomputes `compute_z(pattern)` in $O(m)$ time/space and slides the same `[l, r)` Z-box over `text` against `pattern`, safely supporting arbitrary bytes (including `'$'` and `'\0'`).

---

## Complexity

| Function | Time Complexity | Space Complexity |
| :--- | :--- | :--- |
| `compute_z(s)` | $O(n)$ | $O(n)$ (output Z-array) |
| `z_search(text, pattern)` | $O(n + m)$ | $O(m)$ auxiliary (`compute_z(pattern)`), plus $O(\text{matches})$ output |

*(Where $n = |s|$ or $|\text{text}|$, and $m = |\text{pattern}|$.)*

---

## Usage Guidance

**C++23 ([`z_algorithm.hpp`](z_algorithm.hpp)):**
```cpp
#include "algorithms/strings/z_algorithm/z_algorithm.hpp"

auto z   = algo::strings::compute_z("aabcaabxaaaz");       // {0, 1, 0, 0, 3, 1, 0, 0, 2, 2, 1, 0}
auto idx = algo::strings::z_search("price$10$10$20", "$10"); // {5, 8}
```

**Python 3 ([`z_algorithm.py`](z_algorithm.py)):**
```python
from z_algorithm import compute_z, z_search

z = compute_z("aabcaabxaaaz")         # [0, 1, 0, 0, 3, 1, 0, 0, 2, 2, 1, 0]
idx = z_search("price$10$10$20", "$10")  # [5, 8]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R ZAlgorithm --output-on-failure
python -m unittest discover -s algorithms/strings/z_algorithm
```

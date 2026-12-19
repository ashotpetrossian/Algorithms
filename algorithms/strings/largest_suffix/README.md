# Lexicographically Largest Suffix (Maximum Suffix)

Finds the starting index (and zero-copy view) of the lexicographically largest suffix $S_i = s[i..n-1]$ of a string $s$ of length $n$ in **$O(n)$ time** and **$O(1)$ extra space** (no suffix array, suffix automaton, or extra buffer allocation).

![Lexicographically largest suffix animation](animation.svg)

---

## Core Idea

Maintain two candidate starting indices $0 \le i < j$ and a matched prefix length $k \ge 0$ satisfying $s[i..i+k-1] = s[j..j+k-1]$:

- **Match (`s[i + k] == s[j + k]`):** Extend the common prefix by setting `++k`.
- **Candidate `i` loses (`s[i + k] < s[j + k]`):** Eliminate the entire range $[i, i + k]$ at once. Because indices in $(i, j)$ were already eliminated, jump directly to `i = max(i + k + 1, j)`, `j = i + 1`, `k = 0`.
- **Challenger `j` loses (`s[i + k] > s[j + k]`):** Eliminate the entire range $[j, j + k]$ at once by jumping `j += k + 1`, `k = 0`.

When `j + k == n`, the loop terminates and `i` is the starting index of the unique largest suffix.

### Trace on `"cacacb"`

1. `(i=0, j=1, k=0)`: `'c' > 'a'` $\implies$ `j = 2` (eliminates `1`).
2. `(i=0, j=2, k=0..3)`: `"cac"` matches `"cac"` (`k` grows $0 \to 1 \to 2 \to 3$, overlapping at index `2`).
3. `(i=0, j=2, k=3)`: `s[3] = 'a' < s[5] = 'b'` $\implies$ `[0..3]` all lose; leap `i = max(0 + 3 + 1, 2) = 4`, `j = 5`, `k = 0`.
4. `(i=4, j=5, k=0)`: `'c' > 'b'` $\implies$ `j = 6 == n`, loop ends and returns `i = 4` (`"cb"`).

*(Note: when $i + k + 1 < j$, such as `"baac"` at `(i=0, j=3, k=0)`, `max(i + k + 1, j)` advances `i` to `j = 3` instead of re-testing already-eliminated indices in $(i, j)$.)*

---

## Proof of Correctness & Linear Time

1. **Range Elimination Lemma:** Suppose $s[i..i+k-1] = s[j..j+k-1]$ and $s[i + k] < s[j + k]$. For every offset $0 \le p \le k$:
   - $S_{i+p}$ and $S_{j+p}$ share the prefix $s[i+p..i+k-1] = s[j+p..j+k-1]$ of length $k - p$.
   - At position $k - p$, $s[i + k] < s[j + k]$, so $S_{i+p} < S_{j+p}$ strictly.
   - Hence **no index in $[i, i + k]$ can start the maximum suffix**. By symmetry, if $s[i + k] > s[j + k]$, **no index in $[j, j + k]$ can start the maximum suffix**.

2. **Loop Invariant:** Before each iteration, $0 \le i < j \le n$, $s[i..i+k-1] = s[j..j+k-1]$, and every index $m \in [0, j - 1] \setminus \{i\}$ has been proven strictly smaller than some other suffix:
   - If `s[i + k] > s[j + k]`, indices $[j, j + k]$ are eliminated and `j` jumps to `j + k + 1`, preserving the invariant.
   - If `s[i + k] < s[j + k]`, indices $[i, i + k]$ are eliminated and $(i, j)$ were already eliminated:
     - When $i + k + 1 \le j$, all of $[0, j - 1]$ are eliminated and $j$ is the earliest surviving candidate.
     - When $i + k + 1 > j$, $j \in [i + 1, i + k]$ is also eliminated, so $i + k + 1$ is the earliest surviving candidate.
     - Thus $i' = \max(i + k + 1, j)$ and $j' = i' + 1$ preserve the invariant.

3. **Termination (`j + k == n`):** For any $p \in [j, n - 1]$, write $p = j + d$ ($0 \le d < k$). Because $s[i..i+k-1] = s[j..n-1]$, we have $s[i+d..i+k-1] = s[j+d..n-1] = S_p$. Since $i + d < j + d = p$, $S_p$ is a strict proper prefix of $S_{i+d}$, so $S_p < S_{i+d}$. Therefore no index in $[j, n - 1]$ can be maximal; since every index in $[0, j - 1] \setminus \{i\}$ is eliminated, $S_i$ is the unique lexicographically largest suffix.

4. **Linear Time ($O(n)$):** Track the potential $\Phi = i + j + k$ (initially $\Phi = 1$):
   - On a match (`++k`): $\Delta\Phi = +1$.
   - On `s[i + k] < s[j + k]`: $i' \ge i + k + 1$ and $j' = i' + 1 \ge j + 1$, so $\Delta\Phi = (i' + j') - (i + j + k) \ge 2$.
   - On `s[i + k] > s[j + k]`: $j' = j + k + 1$, so $\Delta\Phi = (i + j + k + 1) - (i + j + k) = +1$.
   - While the loop runs, $i < j$ and $j + k < n$, so $\Phi \le (n - 2) + (n - 1) = 2n - 3$. Hence the loop executes at most $2n - 3$ iterations (for $n \ge 2$), with $O(1)$ work per iteration.

---

## Complexity & Edge Cases

| Metric | Bound | Notes |
| :--- | :--- | :--- |
| **Time Complexity** | $O(n)$ | Strictly $< 2n$ character comparisons |
| **Space Complexity** | $O(1)$ | Only three index variables (`i`, `j`, `k`) |

- **Empty string (`""`):** Returns index `0` and `""`.
- **Binary / non-ASCII data:** C++ compares bytes via `unsigned char` (matching `std::string_view::operator>` and handling embedded `'\0'` bytes); Python compares Unicode code points (matching `max(s[i:])`).

---

## Usage Guidance

**C++23 ([`largest_suffix.hpp`](largest_suffix.hpp)):**
```cpp
#include "algorithms/strings/largest_suffix/largest_suffix.hpp"

constexpr auto idx = algo::strings::largest_suffix_index("cacacb"); // 4
constexpr auto suf = algo::strings::largest_suffix("leetcode");     // "tcode" (zero-copy string_view)
```

**Python 3 ([`largest_suffix.py`](largest_suffix.py)):**
```python
from largest_suffix import largest_suffix, largest_suffix_index

idx = largest_suffix_index("cacacb")  # 4
suf = largest_suffix("leetcode")      # "tcode"
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R LargestSuffix --output-on-failure
python -m unittest discover -s algorithms/strings/largest_suffix
```

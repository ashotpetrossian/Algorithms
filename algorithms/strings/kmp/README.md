# Knuth–Morris–Pratt (KMP) String Matching

Finds all occurrences (including overlaps) of pattern $P$ (length $m$) inside text $T$ (length $n$) in worst-case **$O(n + m)$** time without ever moving the text pointer $i$ backward.

![KMP animation](animation.svg)

---

## Core Idea & Walkthrough

Naive string matching restarts at $i - j + 1$ whenever a mismatch occurs after matching $j$ characters, costing $O(nm)$ time on repetitive inputs like `T = "aaaa...b"`, `P = "aaa...c"`.

KMP avoids re-reading text by precomputing the **prefix function** (`lps[k]`, Longest Proper Prefix which is also a Suffix of `P[0..k]`):

- When $T[i] \neq P[j]$ after matching $P[0..j-1] = T[i-j..i-1]$, the longest proper prefix of $P[0..j-1]$ that still matches the suffix ending at $T[i-1]$ has length $\text{lps}[j - 1]$.
- Therefore we keep $i$ fixed, jump $j \leftarrow \text{lps}[j - 1]$ (reusing the already-matched prefix), and continue comparing against $T[i]$.

For example, with $T = \text{"ababababd"}$ and $P = \text{"ababd"}$ (`lps = [0, 0, 1, 2, 0]`):
1. At alignment `0`, $P[0..3] = \text{"abab"}$ matches $T[0..3]$, then $T[4] = \text{'a'} \neq P[4] = \text{'d'}$.
2. Because $\text{lps}[3] = 2$, the matched `"ab"` prefix ($P[0..1]$) aligns over $T[2..3]$ (`j = 2`, $i$ stays `4`).
3. $T[4..5] = \text{"ab"}$ matches $P[2..3]$, then $T[6] = \text{'a'} \neq P[4] = \text{'d'}$ triggers a second jump $j \leftarrow \text{lps}[3] = 2$ ($i$ stays `6`).
4. Alignment `4` matches $T[6..8] = P[2..4] = \text{"abd"}$, reporting a full match at index `4`.

---

## Proof of Correctness & Linear Time

1. **Border Enumeration Lemma:** Let a *border* of a non-empty string $S$ be any proper prefix of $S$ that is also a suffix of $S$. If $b$ is any border of $P[0..k]$ with $b < \text{lps}[k]$, then $P[0..b-1]$ is also a border of $P[0..\text{lps}[k]-1]$ (since both are suffixes of $P[0..k]$ of lengths $b < \text{lps}[k]$). By induction, iterating $b \leftarrow \text{lps}[b - 1]$ enumerates **every** border of $P[0..k]$ in strictly decreasing length order.
2. **Correctness (`compute_lps` & `kmp_search`):**
   - *Prefix table:* Assume `lps[0..i-1]` are exact. Any border of $P[0..i]$ of length $L > 0$ satisfies $P[i] = P[L - 1]$, and its prefix of length $L - 1$ is a border of $P[0..i-1]$. The `while` loop tests all borders `len` of $P[0..i-1]$ in decreasing order; the first one with $P[i] = P[\text{len}]$ gives the longest border `len + 1`.
   - *Search:* Maintain the loop invariant that at the start of outer iteration $i$, $j$ is the longest border between a prefix of $P$ and a suffix of $T[0..i-1]$ (with $j < m$). By the lemma, the `while` loop skips no valid alignment when $T[i] \neq P[j]$, and when a full match $j = m$ occurs at $i$, resetting $j \leftarrow \text{lps}[m - 1]$ restores the invariant so overlapping occurrences are never missed.
3. **Worst-Case $O(n + m)$ Time (Potential Function $\Phi$):**
   - In `compute_lps`, $\Phi = \text{len}$ starts at $0$, stays $\ge 0$, increases by $1$ at most $m - 1$ times, and strictly decreases on every `while` iteration. Thus the `while` loop runs at most $m - 1$ times total $\implies O(m)$.
   - In `kmp_search`, $\Phi = j$ starts at $0$, stays $\ge 0$, increases by $1$ at most $n$ times, and strictly decreases on every `while` iteration (including resets $j \leftarrow \text{lps}[m-1] < m$). Thus the `while` loop runs at most $n$ times total $\implies O(n)$ search, $O(n + m)$ overall.

---

## Complexity & Edge Cases

| Metric | Bound | Notes |
| :--- | :--- | :--- |
| **Preprocessing Time** | $O(m)$ | Builds `lps` of length $m$ |
| **Search Time** | $O(n)$ | Single forward pass over $T$ |
| **Total Time** | $O(n + m)$ | Worst-case guaranteed |
| **Auxiliary Space** | $O(m)$ | Stores `lps` (plus output indices) |

- Empty `pattern` or `pattern.size() > text.size()` returns empty (`{}` / `[]`).
- Binary-safe: operates over exact string lengths and handles embedded NUL (`\0`) bytes cleanly.
- Overlapping matches are returned in strictly increasing 0-based start index order.

---

## Usage Guidance

**C++23 ([`kmp.hpp`](kmp.hpp)):**
```cpp
#include "algorithms/strings/kmp/kmp.hpp"

auto lps = algo::strings::compute_lps("ababd");          // {0, 0, 1, 2, 0}
auto idx = algo::strings::kmp_search("aaaaa", "aa");     // {0, 1, 2, 3}
```

**Python 3 ([`kmp.py`](kmp.py)):**
```python
from kmp import compute_lps, kmp_search

lps = compute_lps("ababd")          # [0, 0, 1, 2, 0]
idx = kmp_search("aaaaa", "aa")     # [0, 1, 2, 3]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R Kmp --output-on-failure
python -m unittest discover -s algorithms/strings/kmp
```

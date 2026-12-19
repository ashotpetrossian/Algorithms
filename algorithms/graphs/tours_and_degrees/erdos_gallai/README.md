# Erdős–Gallai Theorem (Graphical Degree Sequence)

Determines in **$O(n)$ time** whether a given sequence of vertex degrees can be realized by a **simple undirected graph** (no self-loops and no parallel edges).

![Erdos-Gallai visualization](animation.svg)

---

## Theorem & Core Idea

Let $d_1 \ge d_2 \ge \dots \ge d_n$ be sorted in non-increasing order. The sequence is **graphical** if and only if:

1. $0 \le d_i \le n - 1$ for every $i \in \{1, \dots, n\}$.
2. $\sum_{i=1}^n d_i$ is **even** (Handshaking Lemma).
3. For every $k \in \{1, \dots, n\}$:
   $$\sum_{i=1}^{k} d_i \;\le\; k(k - 1) + \sum_{i=k+1}^{n} \min(d_i, k)$$

**Why $O(n)$ instead of $O(n \log n)$?**
1. **Linear-time sort:** Since every valid degree satisfies $d_i \in [0, n-1]$, **counting sort** orders the sequence into $d_1 \ge d_2 \ge \dots \ge d_n$ in $O(n)$ time.
2. **Monotone pointer $w$:** As $k$ increases from $1$ to $n$, the threshold $k$ rises, so the last index $w = \max(\{0\} \cup \{i : d_i \ge k\})$ can only **decrease** monotonically. Letting $s = \max(w, k)$:
   $$\sum_{i=k+1}^{n} \min(d_i, k) \;=\; k \cdot (s - k) + \sum_{i=s+1}^{n} d_i$$
   The first term counts the $s - k$ tail elements with $d_i \ge k$ (each clipped to $k$), and the second term reads the unclipped suffix sum in $O(1)$ from a precomputed suffix-sum array. Across all $k = 1 \dots n$, $w$ moves at most $n$ steps total, giving $O(n)$ overall time.

---

## Proof of Correctness

**Necessity of Conditions 1–3:**
- **Condition 1 ($0 \le d_i \le n - 1$):** A simple graph has no self-loops or parallel edges, so a vertex can connect to at most the $n - 1$ other vertices.
- **Condition 2 (Even sum):** Every edge contributes $2$ to $\sum_{i=1}^n d_i$ (Handshaking Lemma).
- **Condition 3 (Prefix vs. capacity):** Partition the vertices into the $k$ highest-degree vertices $S = \{v_1, \dots, v_k\}$ and the remaining tail $T = \{v_{k+1}, \dots, v_n\}$. The left-hand side $\sum_{i=1}^k d_i$ counts every edge endpoint incident to $S$:
  - Edges with **both** endpoints in $S$ contribute $2$ endpoints each, at most $2 \binom{k}{2} = k(k - 1)$ in total.
  - Each vertex $v_i \in T$ ($i > k$) can send at most one edge to each of the $k$ vertices in $S$, and has at most $d_i$ incident edges overall, so it contributes at most $\min(d_i, k)$ endpoints to $S$.

  Summing both upper bounds gives $\sum_{i=1}^k d_i \le k(k - 1) + \sum_{i=k+1}^n \min(d_i, k)$.

**Sufficiency:**
Erdős & Gallai (1960) proved that Conditions 1–3 are also sufficient (e.g., via induction on $\sum d_i$ and degree-preserving $2$-edge switches, or via equivalence to the constructive Havel–Hakimi reduction, which our test suite exhaustively cross-checks for all $n \le 6$). Edge cases: the empty sequence ($n = 0$) and all-zero sequences are trivially graphical.

---

## Complexity

| Metric | Bound |
| :--- | :--- |
| **Time Complexity** | $O(n)$ (counting sort + suffix sums + monotone two-pointer) |
| **Space Complexity** | $O(n)$ (frequency histogram, sorted copy, and suffix-sum array; caller input is not mutated) |

---

## Usage Guidance

**C++23 ([`erdos_gallai.hpp`](erdos_gallai.hpp)):**
```cpp
#include "algorithms/graphs/tours_and_degrees/erdos_gallai/erdos_gallai.hpp"
#include <vector>

bool ok = algo::graph::is_graphical_sequence(std::vector<int>{3, 3, 2, 2});  // true
bool bad = algo::graph::is_graphical_sequence(std::vector<int>{3, 3, 3, 1}); // false
```

**Python 3 ([`erdos_gallai.py`](erdos_gallai.py)):**
```python
from erdos_gallai import is_graphical_sequence
ok = is_graphical_sequence([3, 3, 2, 2])   # True
bad = is_graphical_sequence([3, 3, 3, 1])  # False
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R ErdosGallai --output-on-failure
python -m unittest discover -s algorithms/graphs/tours_and_degrees/erdos_gallai
```

# Floyd–Warshall All-Pairs Shortest Paths

Computes shortest-path distances and reconstructible paths between **every pair of vertices** $(i, j)$ in **$O(V^3)$** time, supporting negative edge weights and exact negative-cycle propagation.

![Floyd-Warshall animation](animation.svg)

---

## Core Idea

Let $\text{dp}^{(k)}[i][j]$ be the shortest path from $i$ to $j$ whose **intermediate** vertices are restricted to $\{0, 1, \dots, k - 1\}$. Allowing vertex $k$ as an intermediate yields:

$$\text{dp}^{(k+1)}[i][j] = \min\!\Big(\text{dp}^{(k)}[i][j],\;\; \text{dp}^{(k)}[i][k] + \text{dp}^{(k)}[k][j]\Big)$$

After all $V$ pivot iterations, a vertex $k$ lies on or reaches a negative-weight cycle iff `dist[k][k] < 0`. A second $O(V^3)$ sweep marks every pair $(i, j)$ with a walk $i \rightsquigarrow k \rightsquigarrow j$ as $-\infty$ (`kNegInf`), while keeping `next[i][j]` clean for $O(V)$ path reconstruction on unaffected pairs.

---

## Proof of Correctness

**Induction on $k = 0, 1, \dots, V$:**
- **Base case ($k = 0$):** No intermediate vertices are allowed, so $\text{dp}^{(0)}[i][j]$ is the minimum direct edge weight $w(i, j)$ (or $0$ on the diagonal, $\infty$ if absent).
- **Inductive step:** Consider any shortest walk $P$ from $i$ to $j$ using intermediates in $\{0, \dots, k\}$ (a simple path when no negative cycles exist).
  - If $P$ does **not** use $k$ as an intermediate, its cost is $\text{dp}^{(k)}[i][j]$.
  - If $P$ **does** use $k$, it splits into optimal subpaths $i \rightsquigarrow k$ and $k \rightsquigarrow j$ using intermediates only in $\{0, \dots, k - 1\}$, of cost $\text{dp}^{(k)}[i][k] + \text{dp}^{(k)}[k][j]$.
- **In-place safety:** During iteration $k$, $\text{dp}[i][k]$ and $\text{dp}[k][j]$ are read to update $\text{dp}[i][j]$. If $\text{dp}[k][k] \ge 0$, neither $\text{dp}[i][k]$ nor $\text{dp}[k][j]$ can improve through $k$; if $\text{dp}[k][k] < 0$, Phase 2 explicitly detects and propagates $-\infty$ across every reachable $(i, j)$ pair.
- **Overflow-safe sentinels (C++):** Edge weights must lie strictly inside $(-\text{kInf}, +\text{kInf})$ where $\text{kInf} = 2^{60}$. Phase 1 clamps finite sums to $[\text{kNegInf} + 1, \text{kInf} - 1]$ to avoid signed 64-bit overflow while keeping $\text{kNegInf}$ reserved exclusively for Phase 2 negative cycles.

---

## Complexity

| Metric | Bound | Notes |
| :--- | :--- | :--- |
| **Time Complexity** | $O(V^3)$ | Two $V^3$ passes (relaxation + negative-cycle propagation) |
| **Space Complexity** | $O(V^2)$ | Distance matrix `dist` and successor matrix `next` |
| **Path Reconstruction** | $O(V)$ | Follow `next[cur][v]` per query via `reconstruct_path(u, v)` |

---

## Usage Guidance

**C++23 ([`floyd_warshall.hpp`](floyd_warshall.hpp)):**
```cpp
#include "algorithms/graphs/shortest_paths/floyd_warshall/floyd_warshall.hpp"

algo::graph::FloydWarshall fw(4, {
    {0, 1, 3}, {0, 3, 9}, {1, 2, 4}, {2, 0, 2}, {2, 3, 1}, {3, 1, -2}
});
auto path = fw.reconstruct_path(0, 3); // Found, distance=8, {0, 1, 2, 3}
```

**Python 3 ([`floyd_warshall.py`](floyd_warshall.py)):**
```python
from floyd_warshall import FloydWarshall

fw = FloydWarshall(4, [(0, 1, 3), (0, 3, 9), (1, 2, 4), (2, 0, 2), (2, 3, 1), (3, 1, -2)])
res = fw.reconstruct_path(2, 1)  # PathStatus.FOUND, distance=-1, vertices=[2, 3, 1]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R FloydWarshall --output-on-failure
python -m unittest discover -s algorithms/graphs/shortest_paths/floyd_warshall
```

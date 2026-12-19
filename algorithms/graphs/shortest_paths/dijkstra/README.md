# Dijkstra's Single-Source Shortest Paths

Computes exact shortest-path distances and predecessor trees from a source vertex $s$ to all vertices in a weighted graph with **non-negative edge weights** ($w \ge 0$) in **$O((V + E) \log V)$** time.

![Dijkstra animation](animation.svg)

---

## Core Idea

Maintain tentative distances $\text{dist}[v]$ initialized to $\infty$ (with $\text{dist}[s] = 0$) and a binary min-heap of candidate pairs $(d, u)$. Repeatedly pop the minimum pair $(d, u)$:
1. **Lazy deletion:** If $d > \text{dist}[u]$, a shorter path to $u$ was already discovered after this pair was pushed, so discard it as **stale**. (This avoids implementing `decrease-key` on a binary heap.)
2. **Greedy settle & relax:** Otherwise $d = \text{dist}[u]$, so $u$ is permanently **settled**. Relax every outgoing edge $(u, v, w)$: if $d + w < \text{dist}[v]$, update $\text{dist}[v] \gets d + w$, set $\text{parent}[v] \gets u$, and push $(\text{dist}[v], v)$.

---

## Proof of Correctness (Greedy Settling Invariant)

**Invariant:** Whenever a vertex $u$ is settled (popped for the first time with $d = \text{dist}[u]$), its distance equals the true shortest-path distance $\delta(s, u)$.

**Proof by Contradiction:**
At initialization, $\text{dist}[s] = 0$. Since all edge weights satisfy $w \ge 0$, every path from $s$ to $s$ has weight $\ge 0$, so $\delta(s, s) = 0 = \text{dist}[s]$; hence $s$ is settled first with exact distance.

Suppose for contradiction that some vertex violates the invariant, and let $u \ne s$ be the **first** vertex settled with $\text{dist}[u] > \delta(s, u)$. Let $S$ be the set of vertices settled strictly before $u$ (so $s \in S$ and $u \notin S$), and let $P^*$ be a shortest path from $s$ to $u$. Because $P^*$ starts in $S$ and ends outside $S$, it must contain a first edge $(x, y)$ crossing from $x \in S$ to $y \notin S$ (possibly $y = u$).
- **Prefix optimality:** Since $P^*$ is a shortest path, its prefix from $s$ to $x$ is a shortest path of length $\delta(s, x)$, and $\delta(s, y) = \delta(s, x) + w(x, y)$.
- **Settled predecessor:** Because $x \in S$ was settled strictly before $u$, minimality of $u$ gives $\text{dist}[x] = \delta(s, x)$. When $x$ was settled, edge $(x, y)$ was relaxed, ensuring:
  $$\text{dist}[y] \le \text{dist}[x] + w(x, y) = \delta(s, x) + w(x, y) = \delta(s, y).$$
- **Non-negative suffix:** Because all edge weights are **non-negative** ($w \ge 0$), the subpath of $P^*$ from $y$ to $u$ has non-negative total weight, so $\delta(s, y) \le \delta(s, u)$.

Chaining these inequalities yields:
$$\text{dist}[y] \le \delta(s, y) \le \delta(s, u) < \text{dist}[u] < \infty.$$
Because $y \notin S$ and $\text{dist}[y]$ is finite, the current heap contains the active pair $(\text{dist}[y], y)$ with key strictly smaller than $\text{dist}[u]$, contradicting that the min-heap popped $u$ before $y$. $\blacksquare$

*(Note: A single negative edge can violate $\delta(s, y) \le \delta(s, u)$, which is why `dijkstra` explicitly rejects $w < 0$.)*

---

## Complexity & Contract

| Metric | Bound / Behavior |
| :--- | :--- |
| **Time Complexity** | $O((V + E) \log V)$ for simple graphs ($O((V + E) \log(V + E))$ with parallel edges via lazy deletion) |
| **Space Complexity** | $O(V + E)$ for adjacency lists, distance/parent vectors, and heap entries |
| **Unreachable Sentinel** | `DijkstraResult::kInf` (`INT64_MAX`) in C++; `math.inf` in Python |
| **Error Guarantees** | Rejects $w < 0$ (`std::invalid_argument` / `ValueError`), out-of-range vertices (`std::out_of_range` / `IndexError`), and C++ `int64_t` sums $\ge \text{kInf}$ (`std::overflow_error`) |

---

## Usage Guidance

**C++23 ([`dijkstra.hpp`](dijkstra.hpp)):**
```cpp
#include "algorithms/graphs/shortest_paths/dijkstra/dijkstra.hpp"

auto res = algo::graph::dijkstra(
    5,
    {{0, 1, 10}, {0, 2, 3}, {1, 2, 1}, {1, 3, 2}, {2, 1, 4}, {2, 4, 2}},
    0,
    /*directed=*/true);

if (res.is_reachable(3)) {
    auto path = res.reconstruct_path(3); // {0, 2, 1, 3}, cost res.distances[3] == 9
}
```

**Python 3 ([`dijkstra.py`](dijkstra.py)):**
```python
from dijkstra import dijkstra

res = dijkstra(
    5,
    [(0, 1, 10), (0, 2, 3), (1, 2, 1), (1, 3, 2), (2, 1, 4), (2, 4, 2)],
    source=0,
    directed=True,
)
if res.is_reachable(3):
    path = res.reconstruct_path(3)  # [0, 2, 1, 3], cost res.distances[3] == 9
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R Dijkstra --output-on-failure
python -m unittest discover -s algorithms/graphs/shortest_paths/dijkstra
```

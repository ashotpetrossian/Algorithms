# A\* (A-Star) Best-First Shortest Path Search

Finds an **exact minimum-cost path** between a source and target by prioritizing vertices with the smallest estimated total path cost $f(u) = g(u) + h(u)$, where $g(u)$ is the shortest known distance from `source` to $u$ and $h(u)$ is an **admissible heuristic** estimating the remaining distance to `target`.

![A* search navigating around an obstacle with live priority queue](animation.svg)

Includes both:
- **`astar_search`** — general weighted directed or undirected graphs with any user-supplied non-negative heuristic (supports node re-opening).
- **`astar_grid`** — 4-directional 2D grid pathfinding using the Manhattan heuristic $h(r, c) = |r - r_g| + |c - c_g|$.

---

## Core Idea

Instead of expanding vertices uniformly in all directions like Dijkstra ($h \equiv 0$), A\* pops the open vertex minimizing:

$$f(u) = g(u) + h(u)$$

When two vertices tie on $f(u)$, the min-heap breaks ties by smaller $h(u)$ (equivalently larger $g(u)$), steering exploration along the most promising frontier directly toward the goal. Because stale heap entries are skipped (`g > g_score[u]`) and strict improvements (`new_g < g_score[v]`) re-enqueue vertices, the algorithm remains optimal even if $h$ is admissible but inconsistent.

---

## Proof of Optimality

**Definition (Admissibility):** A heuristic $h$ is *admissible* if $0 \le h(u) \le h^*(u)$ for every vertex $u$, where $h^*(u)$ is the true shortest-path cost from $u$ to `target` (in particular, $0 \le h(\text{target}) \le h^*(\text{target}) = 0 \implies h(\text{target}) = 0$).

**Theorem:** With non-negative edge weights and an admissible heuristic (allowing re-opening whenever a strictly smaller $g(v)$ is discovered), the first time `target` is popped from the priority queue, $g(\text{target}) = C^*$, the true optimal path cost.

**Proof by Contradiction:**
Suppose `target` is popped with $g(\text{target}) > C^*$ (which implies `target` $\ne$ `source`, since $g(\text{source}) = 0$). Let $P^* = (s = v_0, v_1, \dots, v_k = t)$ be an optimal path of cost $C^*$. At the moment `target` is popped, let $v_i$ be the **first** vertex along $P^*$ that has not yet been expanded with its optimal distance $g^*(v_i)$:
- Either $i = 0$ (so $v_0 = s$ is still in the open heap with $g(s) = 0 = g^*(s)$), or $i \ge 1$ and every predecessor $v_0, \dots, v_{i-1}$ was already expanded with $g(v_j) = g^*(v_j)$. In the latter case, when $v_{i-1}$ relaxed edge $(v_{i-1}, v_i)$, vertex $v_i$ was placed in (or already present in) the open heap with $g(v_i) = g^*(v_i)$ and has not yet been popped at that score.
- By admissibility of $h$:
  $$f(v_i) = g^*(v_i) + h(v_i) \le g^*(v_i) + h^*(v_i) = C^*$$
- Meanwhile, at `target`, $h(t) = 0$, so $f(t) = g(t) + h(t) = g(t) > C^* \ge f(v_i)$.

Thus $v_i$ has a strictly smaller $f$-key in the min-heap than `target`, contradicting that `target` was popped first. $\blacksquare$

*(Note: If $h$ is also **consistent**, meaning $h(u) \le w(u, v) + h(v)$ for every edge $(u, v)$ — as holds for Manhattan distance on 4-neighbor grids — then $f$-values along any path are non-decreasing and each vertex is expanded at most once.)*

---

## Complexity

| Metric | Bound |
| :--- | :--- |
| **Time (Consistent $h$)** | $O((V + E) \log V)$ worst case (same as Dijkstra; for $R \times C$ grid, $O(RC \log(RC))$) |
| **Time (Inconsistent Admissible $h$)** | Exponential worst-case re-openings in adversarial graphs; optimal without closed-set lock |
| **Space Complexity** | $O(V + E)$ for `astar_search`; $O(RC)$ for `astar_grid` |

---

## Usage Guidance

**C++23 ([`astar.hpp`](astar.hpp)):**
```cpp
#include "algorithms/graphs/shortest_paths/astar/astar.hpp"

// 2D grid pathfinding (0 = walkable, non-zero = obstacle)
auto grid_res = algo::graph::astar_grid({{0, 0, 1, 0}, {0, 0, 0, 0}}, {0, 0}, {0, 3});
// grid_res->cost == 5, grid_res->path == {{0,0}, {0,1}, {1,1}, {1,2}, {1,3}, {0,3}}

// General weighted graph with custom admissible heuristic
auto graph_res = algo::graph::astar_search(
    4, {{0, 1, 2}, {1, 3, 4}, {0, 2, 1}, {2, 3, 6}},
    0, 3, [](std::size_t v) { return v == 3 ? 0 : 1; });
```

**Python 3 ([`astar.py`](astar.py)):**
```python
from astar import astar_grid, astar_search

grid_res = astar_grid([[0, 0, 1, 0], [0, 0, 0, 0]], (0, 0), (0, 3))
graph_res = astar_search(
    4, [(0, 1, 2), (1, 3, 4), (0, 2, 1), (2, 3, 6)],
    0, 3, lambda v: 0 if v == 3 else 1,
)
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R AStar --output-on-failure
python -m unittest discover -s algorithms/graphs/shortest_paths/astar
```

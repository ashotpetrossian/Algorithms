# Bridges (Cut Edges) — Iterative Tarjan DFS

Finds all **bridges** (edges whose removal increases the number of connected components) in an undirected graph or multigraph in $O(V + E)$ DFS time using an explicit stack.

![Bridges animation](animation.svg)

---

## Core Idea

During a depth-first search, each vertex $u$ records:
- `disc[u]`: its discovery timestamp in DFS order.
- `low[u]`: the smallest `disc` timestamp reachable from $u$'s DFS subtree $T_u$ using tree edges plus at most one non-tree edge (excluding the parent tree edge).

A tree edge $(u, v)$ with $u = \text{parent}[v]$ is a bridge **if and only if** `low[v] > disc[u]` — meaning no vertex inside $v$'s subtree has an alternate path back to $u$ or any ancestor of $u$.

Unlike naive vertex-parent checks (`v != parent[u]`), this implementation tracks the **exact edge ID** used to enter $u$ (`id == parent_edge[u]`). In a multigraph, a second parallel edge between $u$ and $v$ has a distinct edge ID, so it updates `low[v] = min(low[v], disc[u])` and is never falsely flagged as a bridge.

---

## Proof of Correctness

1. **Non-tree edges are never bridges:**
   Let $F$ be the DFS spanning forest of $G$. Any edge $(x, y) \notin F$ connects two vertices already joined by a unique path in $F$. Removing $(x, y)$ leaves $F$ intact, so connectivity is unchanged.

2. **No cross-edges in undirected DFS:**
   For any edge $(x, y) \notin F$ with $\text{disc}[x] < \text{disc}[y]$, vertex $y$ cannot already be finished when $x$ scans $(x, y)$ (otherwise $x$ would have been reached from $y$ earlier). Thus $y$ is still active or unvisited during $x$'s visit, implying $y \in T_x$ (ancestor–descendant relationship).

3. **Exact criterion for tree edge $e = (u, v)$ ($u = \text{parent}[v]$):**
   Removing $e$ disconnects $T_v$ from the rest of $u$'s component if and only if no edge $e' \neq e$ connects a vertex $x \in T_v$ to a vertex $w \notin T_v$.
   - By (2), any such edge $e' = (x, w)$ must make $w$ a proper ancestor of $v$ — either $w = u$ (a parallel edge with `id != parent_edge[v]`) or a strict ancestor of $u$ — so $\text{disc}[w] \le \text{disc}[u]$.
   - Conversely, every vertex in $T_v$ has discovery time $\ge \text{disc}[v] > \text{disc}[u]$, so any edge $e' = (x, w) \neq e$ with $x \in T_v$ and $\text{disc}[w] \le \text{disc}[u]$ must satisfy $w \notin T_v$.
   - Self-loops ($x = w$) satisfy $x, w \in T_v$ and never cross the cut, and backward scans $(w, x)$ from an ancestor $w$ see $\text{disc}[x] > \text{disc}[w] \ge \text{low}[w]$, leaving $\text{low}[w]$ unchanged.

   Hence an alternate path between $T_v$ and $V \setminus T_v$ exists $\iff \text{low}[v] \le \text{disc}[u]$. Negating gives:
   $$(u, v) \text{ is a bridge} \iff \text{low}[v] > \text{disc}[u].$$

---

## Complexity

| Metric | Bound | Notes |
| :--- | :--- | :--- |
| **DFS Traversal Time** | $O(V + E)$ | Each vertex and edge is inspected $O(1)$ times via an explicit stack |
| **Total Time (with sorted output)** | $O(V + E + B \log B) \subseteq O(V \log V + E)$ | At most $B \le V - 1$ tree edges can be bridges, sorted lexicographically |
| **Space Complexity** | $O(V + E)$ | Adjacency lists plus `disc`, `low`, `parent`, `parent_edge`, and explicit stack |

---

## Usage Guidance

- Output pairs `(u, v)` are normalized so `u < v` and sorted lexicographically.
- Self-loops are ignored (never bridges), parallel edges are handled accurately, and disconnected graphs are supported.
- Vertex indices outside $[0, V - 1]$ raise `std::out_of_range` (C++) / `IndexError` (Python); negative `num_vertices` in Python raises `ValueError`.

**C++23 ([`bridges.hpp`](bridges.hpp)):**
```cpp
#include "algorithms/graphs/connectivity/bridges/bridges.hpp"

auto br = algo::graph::find_bridges(6, {{0, 1}, {1, 2}, {2, 0}, {2, 3}, {3, 4}, {4, 5}, {5, 3}});
// br == {{2, 3}}
```

**Python 3 ([`bridges.py`](bridges.py)):**
```python
from bridges import find_bridges

br = find_bridges(6, [(0, 1), (1, 2), (2, 0), (2, 3), (3, 4), (4, 5), (5, 3)])
# br == [(2, 3)]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R Bridges --output-on-failure
python -m unittest discover -s algorithms/graphs/connectivity/bridges
```

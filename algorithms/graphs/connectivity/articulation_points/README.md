# Articulation Points (Cut Vertices) — Iterative Tarjan DFS

Finds all **articulation points** (vertices whose removal strictly increases the number of connected components) of an undirected graph in **$O(V + E)$** time without recursion stack overflow.

![Articulation points animation](animation.svg)

---

## Core Idea

During a single DFS pass, record for every vertex $u$:
- **`disc[u]`** — discovery timestamp when $u$ is first visited.
- **`low[u]`** — minimum discovery timestamp reachable from $u$'s DFS subtree using zero or more downward tree edges followed by at most one back-edge.

A vertex $u$ is an articulation point if and only if:
1. **$u$ is a DFS root** and has **at least $2$ DFS tree children** (`child_count[u] > 1`), **OR**
2. **$u$ is not a DFS root** and has some DFS tree child $v$ with **`low[v] >= disc[u]`** (no back-edge from $v$'s subtree bypasses $u$ to reach a strict ancestor of $u$).

---

## Proof of Correctness

By the DFS edge classification theorem on **undirected graphs**, every non-tree edge is a **back-edge** between an ancestor and a descendant; there are **no cross-edges** connecting distinct subtrees.

1. **DFS root ($u$ has no parent):** Since no edges connect distinct child subtrees $T_{v_1}$ and $T_{v_2}$ directly, every path between $T_{v_1}$ and $T_{v_2}$ passes through $u$. Thus removing $u$ disconnects $u$'s connected component iff $u$ has $\ge 2$ DFS tree children.
2. **Non-root ($u$ has parent $p$):** Removing $u$ disconnects some child subtree $T_v$ from $p$'s side of the component iff no vertex in $T_v$ has a back-edge to a strict ancestor $a$ of $u$ (which would satisfy $\text{disc}[a] < \text{disc}[u]$). By induction over the DFS post-order, $\text{low}[v] < \text{disc}[u]$ iff such a bypass edge exists; therefore $u$ is an articulation point iff $\text{low}[v] \ge \text{disc}[u]$ for at least one child $v$.
3. **Why back-edges update with `disc[v]`, not `low[v]`:** Suppose vertex $u$ has two children: $c_1$ reaches an ancestor above $u$ (pulling `low[u] < disc[u]`), while $c_2$ only has a back-edge back to $u$ itself. Updating `low` along that back-edge with `low[u]` instead of `disc[u]` would falsely propagate the bypass from $c_1$'s subtree into $c_2$'s subtree, missing that removing $u$ still isolates $c_2$. Using `disc[v]` prevents cross-subtree leakage.

---

## Complexity & Guarantees

| Metric | Bound / Guarantee |
| :--- | :--- |
| **Time Complexity** | $O(V + E)$ (single pass to build adjacency lists + single iterative DFS) |
| **Space Complexity** | $O(V + E)$ (adjacency lists, $O(V)$ metadata arrays, explicit stack — safe on deep graphs) |
| **Output Order** | Sorted ascending, deduplicated (`0 .. V-1`) |
| **Graph Edge Cases** | Handles disconnected components, isolated vertices, self-loops, and parallel edges |
| **Bounds Validation** | C++ throws `std::out_of_range`; Python raises `ValueError` (`num_vertices < 0`) or `IndexError` (bad vertex ID) |

---

## Usage Guidance

**C++23 ([`articulation_points.hpp`](articulation_points.hpp)):**
```cpp
#include "algorithms/graphs/connectivity/articulation_points/articulation_points.hpp"

auto cuts = algo::graph::find_articulation_points(
    5, {{0, 1}, {1, 2}, {2, 0}, {2, 3}, {3, 4}, {4, 2}}); // {2}
```

**Python 3 ([`articulation_points.py`](articulation_points.py)):**
```python
from articulation_points import find_articulation_points

cuts = find_articulation_points(5, [(0, 1), (1, 2), (2, 0), (2, 3), (3, 4), (4, 2)])  # [2]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R ArticulationPoints --output-on-failure
python -m unittest discover -s algorithms/graphs/connectivity/articulation_points
```

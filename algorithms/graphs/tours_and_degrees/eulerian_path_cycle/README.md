# Eulerian Path & Cycle (Iterative Hierholzer's Algorithm)

Finds a directed trail visiting **every edge exactly once** (either a closed Eulerian cycle or an open Eulerian path) in **$O(V + E)$** time using an explicit stack.

![Hierholzer's Eulerian cycle splicing animation](animation.svg)

---

## Core Idea

Any trail that uses every edge once can be decomposed into a primary walk from `start` to `end` plus closed detour sub-cycles attached along intermediate vertices. Hierholzer's algorithm finds the trail in a single linear pass without backtracking guesses:

1. **Validate degree conditions:**
   - **Eulerian Cycle:** Every vertex satisfies $\text{in}(u) = \text{out}(u)$ (starting at any vertex with $\text{out}(u) > 0$).
   - **Eulerian Path:** Exactly one vertex has $\text{out}(s) - \text{in}(s) = 1$ (start `s`), one has $\text{in}(t) - \text{out}(t) = 1$ (end `t`), and all others have $\text{in}(u) = \text{out}(u)$.
2. **Iterative stack walk & splice:** Push `start` onto an explicit stack. While the top vertex $u$ has an unused outgoing edge $(u, v)$, consume it and push $v$. When $u$ hits a dead-end (no remaining outgoing edges), pop $u$ onto `trail`. Any detour loop still pending at an earlier vertex on the stack is automatically walked when backtracking reaches it and spliced directly into `trail`.
3. **Reverse & verify connectivity:** Reverse `trail` and check `trail.size() == E + 1` to confirm all edges lie in a single component.

*(Note: The diagram above illustrates Hierholzer's splicing mechanism on an undirected graph with even vertex degrees; the implementations below solve the directed case using the exact same stack-splicing invariant.)*

---

## Proof of Correctness

1. **Necessity (Degrees & Single Edge Component):** Every intermediate visit to a vertex consumes 1 incoming edge and 1 outgoing edge, forcing $\text{in}(u) = \text{out}(u)$ on all internal vertices (and also on the endpoints if the trail is closed). Furthermore, because one continuous trail traverses all edges, all non-isolated edges must belong to a single weakly connected component.
2. **Sufficiency & Splicing Invariant:**
   - Starting from `start`, whenever the walk stands at any vertex $u$ other than the designated sink (`t` for a path, `start` for a cycle), we have entered $u$ once more than we exited it (or $u = s$ initially has $\text{out}(s) = \text{in}(s) + 1$). Hence its remaining unused edges satisfy $\text{rem\_out}(u) = \text{rem\_in}(u) + 1 \ge 1$, so the walk **can never get stuck prematurely**.
   - Once the initial walk halts at the sink, removing its edges leaves $\text{rem\_in}'(w) = \text{rem\_out}'(w)$ at **every** vertex $w$.
   - As backtracking pops vertices from the stack onto `trail`, whenever a vertex $u$ still has $\text{rem\_out}'(u) > 0$, the unused subgraph satisfies the balanced-degree cycle condition, so the detour walk from $u$ must close back at $u$ and get appended to `trail` immediately before $u$'s previously recorded suffix.
3. **Post-Order Reversal & Completeness:** Dead-end vertices belong at the end of the current sub-walk, so post-order emission produces the reversed trail. Reversing yields the forward vertex sequence, and checking `trail.size() == E + 1` guarantees no edges were stranded in a disconnected component.

---

## Complexity & Edge Cases

| Metric | Bound |
| :--- | :--- |
| **Time Complexity** | $O(V + E)$ — linear degree scan, CSR construction, stack walk, and trail reversal |
| **Space Complexity** | $O(V + E)$ — degree arrays, flat CSR adjacency, explicit stack, and trail (safe for $E > 10^6$) |

- **Empty edge set:** Returns `is_cycle = true` with `vertices = {}` when $V = 0$, or `{0}` when $V > 0$.
- **Isolated vertices / self-loops / parallel edges:** Fully supported; isolated vertices with degree $0$ are ignored when edges are non-empty.
- **Invalid inputs:** Out-of-range vertex indices raise `std::out_of_range` (C++) / `IndexError` (Python); negative `num_vertices` raises `ValueError` (Python). Missing trails (degree imbalance or disconnected edges) return `std::nullopt` / `None`.

---

## Usage & Tests

**C++23 ([`eulerian_path_cycle.hpp`](eulerian_path_cycle.hpp)):**
```cpp
#include "algorithms/graphs/tours_and_degrees/eulerian_path_cycle/eulerian_path_cycle.hpp"

auto res = algo::graph::find_directed_eulerian_path(
    4, {{0, 1}, {1, 2}, {2, 0}, {1, 3}, {3, 1}});
// res->is_cycle == true, res->vertices.size() == 6
```

**Python 3 ([`eulerian_path_cycle.py`](eulerian_path_cycle.py)):**
```python
from eulerian_path_cycle import find_directed_eulerian_path

res = find_directed_eulerian_path(4, [(0, 1), (1, 2), (2, 0), (1, 3), (3, 1)])
# res.is_cycle is True, len(res.vertices) == 6
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R EulerianPathCycle --output-on-failure
python -m unittest discover -s algorithms/graphs/tours_and_degrees/eulerian_path_cycle
```

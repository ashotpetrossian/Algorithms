# Dinic's Maximum Flow & Mice–Owls Matching

Computes exact maximum $s\text{-}t$ flow in **$O(V^2 E)$** worst-case time on general networks — and **$O(E \sqrt{V})$** on bipartite / unit-capacity networks — by alternating **BFS level graphs** with **DFS blocking flows** accelerated by the Even–Itai **current-arc (`ptr[]`) dead-end pruning** optimization. Includes a full bipartite matching solver for the classic **Mice & Owls** problem.

![Dinic's Algorithm level graph and blocking flow animation](animation.svg)

---

## Core Idea

Instead of re-running BFS after every single augmenting path (as in Edmonds–Karp), Dinic's algorithm sends **an entire blocking flow** in each BFS phase:
1. **Build Level Graph (BFS):** Compute shortest-hop distances $\text{level}[v]$ from $s$ in the residual graph $G_f$, keeping only strictly forward edges with $\text{level}[v] = \text{level}[u] + 1$. If $t$ is unreachable, terminate.
2. **Send Blocking Flow (DFS + `ptr[]`):** Push flow along level-graph paths until no $s \to t$ path remains in the current level graph. Each vertex maintains a current-arc index `ptr[u]` so dead-end edges (whose subtree cannot reach $t$) are **never re-scanned** during the same phase.
3. Repeat until BFS cannot reach $t$.

---

## Proof of Correctness & $O(V^2 E)$ / $O(E \sqrt{V})$ Bounds

**Correctness:** When BFS fails to reach $t$ in $G_f$, no augmenting path exists, so the current flow is maximum by the **Max-Flow Min-Cut Theorem**.

**Time Complexity Proof:**
1. **At most $V - 1$ phases:** After sending a blocking flow in level graph $L$, every remaining $s \to t$ path in $G_f$ must either leave $L$ (taking a same-level or backward edge) or use a newly created backward residual edge. Either way, the shortest-path hop distance $\text{level}[t]$ **strictly increases** by at least $1$ in every phase (e.g., $d(T): 3 \to 4$ in the animation above), bounding the number of BFS phases by $V - 1$.
2. **$O(V E)$ per phase:** Within a single phase, each `ptr[u]` advances at most $\deg(u)$ times across all DFS retreats ($O(E)$ total dead-end work). Every successful path saturates at least one edge along its length $\le V$ (at most $E$ saturations per phase $\implies O(V E)$ flow pushes).
3. Combining $O(V)$ phases $\times O(V E)$ work yields **$O(V^2 E)$** worst-case time.
4. **Unit / Bipartite Networks ($O(E \sqrt{V})$):** On bipartite matching graphs (including **Mice & Owls**, where every mouse vertex has unit incoming capacity $S \to \text{mouse}_i$ and all mouse–hole edges have unit capacity, even when holes accept capacity $> 1$), each blocking-flow phase runs in **$O(E)$** time (every pushed path saturates its $S \to \text{mouse}$ edge and every mouse–hole edge is used at most once per phase). After $\sqrt{M}$ phases, every remaining residual path alternates mouse–hole and has length $d \ge \sqrt{M}$, passing through at least $\lfloor(d-1)/2\rfloor$ distinct mice; since the remaining flow decomposes into **mouse-disjoint** paths, at most $O(\sqrt{M})$ flow units remain $\implies O(\sqrt{M}) \subseteq O(\sqrt{V})$ phases $\times O(E)$ per phase = **$O(E \sqrt{V})$**. $\blacksquare$

---

## Bipartite Matching Application: Mice & Owls

Given $M$ mice at 2D coordinates, $H$ holes with integer capacities, and a survival run radius $R$, how many mice can safely hide before owls strike?

We reduce this directly to maximum flow:
- Add edges $S \to \text{mouse}_i$ with capacity $1$.
- Add edges $\text{mouse}_i \to \text{hole}_j$ with capacity $1$ whenever $(x_i - x_j)^2 + (y_i - y_j)^2 \le R^2$ (computed with exact overflow-free integer arithmetic — zero floating-point rounding).
- Add edges $\text{hole}_j \to T$ with capacity $\text{cap}_j$.

The maximum $S\text{-}T$ flow equals the maximum number of surviving mice!

---

## Complexity

| Network Type | Time Complexity | Space Complexity |
| :--- | :--- | :--- |
| **General Integer / Real Capacities** | $O(V^2 E)$ | $O(V + E)$ |
| **Bipartite / Unit Networks (e.g., Mice & Owls)** | $O(E \sqrt{V})$ | $O(V + E)$ |

---

## Usage Guidance

**C++23 ([`dinic.hpp`](dinic.hpp)):**
```cpp
#include "algorithms/graphs/network_flow/dinic/dinic.hpp"

algo::graph::Dinic d(6);
d.add_edge(0, 1, 10); d.add_edge(0, 2, 10); // ...
auto flow = d.max_flow(0, 5); // 19

auto safe_mice = algo::graph::solve_mice_and_owls(
    {{1, 0}, {0, 1}, {8, 1}, {12, 0}, {12, 4}, {15, 5}},
    {{{1, 1}, 1}, {{10, 2}, 2}, {{14, 5}, 1}},
    /*radius=*/3); // 4
```

**Python 3 ([`dinic.py`](dinic.py)):**
```python
from dinic import Dinic, OwlHole, Point2D, solve_mice_and_owls

d = Dinic(6)
d.add_edge(0, 1, 10)
flow = d.max_flow(0, 5)
safe = solve_mice_and_owls([Point2D(1, 0)], [OwlHole(Point2D(1, 1), 1)], radius=3)
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R Dinic --output-on-failure
python -m unittest discover -s algorithms/graphs/network_flow/dinic
```

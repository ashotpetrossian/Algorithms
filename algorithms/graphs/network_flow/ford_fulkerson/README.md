# Ford–Fulkerson Maximum Flow (DFS)

Computes the **maximum $s \to t$ flow** in a directed capacitated network by repeatedly finding augmenting paths in the **residual graph** via Depth-First Search (DFS).

![Ford-Fulkerson residual graph animation](animation.svg)

---

## Core Idea

Every directed edge $e = (u, v)$ with capacity $c(e)$ and current flow $f(e) \in [0, c(e)]$ is paired with a **reverse residual edge** $e^R = (v, u)$ storing skew-symmetric flow $f(e^R) = -f(e)$ with $c(e^R) = 0$, giving remaining capacity $c_f(e^R) = c(e^R) - f(e^R) = f(e)$. Pushing $\Delta$ units along $e^R$ corresponds to **canceling** $\Delta$ units of flow on $e$, letting the algorithm recover from greedy early choices.

At each iteration, DFS searches the residual graph $G_f$ (edges with $c_f(e) = c(e) - f(e) > 0$) for any simple path $P$ from $s$ to $t$, computes its bottleneck $\Delta = \min_{e \in P} c_f(e)$, and augments every edge on $P$ by $+\Delta$ (and its reverse edge by $-\Delta$).

---

## Proof of Correctness (Max-Flow Min-Cut Theorem)

Let $f$ be a feasible $s$-$t$ flow of value $|f|$ and let $(S, T)$ be any $s$-$t$ cut ($s \in S, t \in T$).

1. **Weak Duality ($|f| \le c(S, T)$):** By flow conservation at all vertices in $S \setminus \{s\}$,
   $$|f| = \sum_{u \in S, v \in T} f(u, v) - \sum_{u \in T, v \in S} f(u, v) \le \sum_{u \in S, v \in T} c(u, v) = c(S, T).$$
2. **Optimality at Termination:** When DFS finds no $s \to t$ path in $G_f$, define $S^* = \{v \in V : v \text{ is reachable from } s \text{ in } G_f\}$ and $T^* = V \setminus S^*$. Clearly $s \in S^*$ and $t \in T^*$.
   - Every forward edge $(u, v) \in S^* \times T^*$ must have $c_f(u, v) = 0 \implies f(u, v) = c(u, v)$ (saturated).
   - Every backward edge $(v, u) \in T^* \times S^*$ must have $f(v, u) = 0$ (otherwise its reverse edge $(u, v)$ would have residual capacity $f(v, u) > 0$, making $v \in S^*$).
   Hence $|f| = c(S^*, T^*)$, achieving the upper bound so $f$ is a **maximum flow** and $(S^*, T^*)$ is a **minimum cut**. $\blacksquare$

*(For integer capacities, each augmentation increases $|f|$ by at least $1$, guaranteeing termination in at most $f^*$ augmentations.)*

---

## Complexity

| Metric | Bound |
| :--- | :--- |
| **Time Complexity** | $O(E \cdot f^*)$ where $f^*$ is the maximum flow value (integer capacities) |
| **Space Complexity** | $O(V + E)$ |

*(For strongly polynomial worst-case bounds independent of $f^*$, see [`edmonds_karp`](../edmonds_karp/README.md) or [`dinic`](../dinic/README.md).)*

---

## Usage Guidance

**C++23 ([`ford_fulkerson.hpp`](ford_fulkerson.hpp)):**
```cpp
#include "algorithms/graphs/network_flow/ford_fulkerson/ford_fulkerson.hpp"
algo::graph::FordFulkerson ff(4);
ff.add_edge(0, 1, 10); ff.add_edge(0, 2, 10);
ff.add_edge(1, 2, 10); ff.add_edge(1, 3, 10); ff.add_edge(2, 3, 10);
auto flow = ff.max_flow(0, 3); // 20
```

**Python 3 ([`ford_fulkerson.py`](ford_fulkerson.py)):**
```python
from ford_fulkerson import FordFulkerson
ff = FordFulkerson(4)
for u, v, c in [(0, 1, 10), (0, 2, 10), (1, 2, 10), (1, 3, 10), (2, 3, 10)]:
    ff.add_edge(u, v, c)
flow = ff.max_flow(0, 3)  # 20
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R FordFulkerson --output-on-failure
python -m unittest discover -s algorithms/graphs/network_flow/ford_fulkerson
```

# Edmonds–Karp Maximum Flow (BFS)

Implements Ford–Fulkerson using **Breadth-First Search (BFS)** to always select a **shortest augmenting path** (minimum number of edges) in the residual graph, achieving strongly polynomial **$O(V E^2)$** worst-case time — completely independent of edge capacity magnitudes.

![Edmonds-Karp BFS augmenting paths animation](animation.svg)

---

## Core Idea

In naive DFS Ford–Fulkerson, alternating across a 1-unit edge between two $10^9$-capacity paths can cause $2 \times 10^9$ augmentations. Edmonds–Karp eliminates this pathology by always augmenting along a BFS shortest path in $G_f$, guaranteeing that the shortest-path hop distance from $s$ to every vertex **never decreases**.

---

## Proof of Correctness & $O(V E^2)$ Bound

**Correctness:** Edmonds–Karp is a valid specialization of Ford–Fulkerson; when BFS can no longer reach $t$ in $G_f$, the Max-Flow Min-Cut Theorem proves the current flow is optimal.

**Polynomial Time Proof (Monotonicity Lemma):**
Let $\delta_f(s, v)$ denote the minimum number of edges from $s$ to $v$ in the residual graph $G_f$.
1. **$\delta_f(s, v)$ never decreases (CLRS Lemma 26.7):** Suppose for contradiction some vertex's shortest-path distance decreases after augmenting along a shortest path $P$; pick $v$ with minimal post-augmentation distance $\delta_{f'}(s, v)$ among all vertices whose distance decreased, and let $u$ precede $v$ on a shortest $s \to v$ path in $G_{f'}$. Then $\delta_{f'}(s, u) \ge \delta_f(s, u)$ by minimality of $v$, so $(u, v)$ could not have existed in $G_f$ (otherwise $\delta_f(s, v) \le \delta_f(s, u) + 1 \le \delta_{f'}(s, u) + 1 = \delta_{f'}(s, v)$, contradiction). Thus $(u, v)$ was newly created by pushing flow on $(v, u) \in P$, meaning $\delta_f(s, u) = \delta_f(s, v) + 1$ — which implies $\delta_{f'}(s, v) = \delta_{f'}(s, u) + 1 \ge \delta_f(s, u) + 1 = \delta_f(s, v) + 2$, contradiction.
2. **Each directed residual edge is critical at most $\lfloor V/2 \rfloor$ times:** An edge $(u, v)$ is *critical* when saturated on $P$ ($\delta_f(s, v) = \delta_f(s, u) + 1$; edges leaving $s$ are critical at most once). Before $(u, v)$ can disappear and reappear in $G_f$, flow must be pushed along its reverse $(v, u)$ on some later shortest path $P'$, requiring $\delta_{f'}(s, u) = \delta_{f'}(s, v) + 1 \ge \delta_f(s, v) + 1 = \delta_f(s, u) + 2$. Thus $\delta(s, u)$ increases by at least $2$ between consecutive saturations of $(u, v)$, bounding its critical appearances by $\lfloor V/2 \rfloor$.
3. Since every augmentation saturates at least one of the $2E$ directed residual edges, there are at most $O(V E)$ augmentations, each taking $O(E)$ BFS time $\implies$ **$O(V E^2)$ total time**. $\blacksquare$

---

## Complexity

| Metric | Bound |
| :--- | :--- |
| **Time Complexity** | $O(V E^2)$ (strongly polynomial, independent of max capacity) |
| **Space Complexity** | $O(V + E)$ |

---

## Usage Guidance

**C++23 ([`edmonds_karp.hpp`](edmonds_karp.hpp)):**
```cpp
#include "algorithms/graphs/network_flow/edmonds_karp/edmonds_karp.hpp"
algo::graph::EdmondsKarp ek(6);
ek.add_edge(0, 1, 10); ek.add_edge(0, 2, 8); ek.add_edge(1, 3, 6);
// ...
auto flow = ek.max_flow(0, 5); // 15
```

**Python 3 ([`edmonds_karp.py`](edmonds_karp.py)):**
```python
from edmonds_karp import EdmondsKarp
ek = EdmondsKarp(6)
ek.add_edge(0, 1, 10)
flow = ek.max_flow(0, 5)
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R EdmondsKarp --output-on-failure
python -m unittest discover -s algorithms/graphs/network_flow/edmonds_karp
```

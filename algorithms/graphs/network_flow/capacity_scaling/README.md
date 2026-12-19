# Capacity Scaling Maximum Flow

A scaling heuristic on top of Ford–Fulkerson that only traverses residual edges with **remaining capacity $\ge \Delta$**, starting from the largest power of two $\Delta = 2^{\lfloor \log_2 U \rfloor} \le U$ (where $U$ is the maximum edge capacity) and halving $\Delta \leftarrow \Delta / 2$ down to $1$. By routing large pipes first, it avoids tiny bottleneck detours and runs in **$O(E^2 \log U)$** worst-case time.

![Capacity Scaling delta-threshold augmenting paths animation](animation.svg)

---

## Core Idea

Instead of exploring arbitrary low-capacity edges immediately, Capacity Scaling restricts DFS to the **$\Delta$-residual graph** $G_f(\Delta)$ containing only edges with $c_f(u, v) \ge \Delta$:
1. Initialize $\Delta = 2^{\lfloor \log_2 U \rfloor}$.
2. Repeatedly find augmenting paths in $G_f(\Delta)$ using DFS (each pushes at least $\Delta$ units of flow) until no $\Delta$-path from $s$ to $t$ exists.
3. Halve $\Delta \leftarrow \lfloor \Delta / 2 \rfloor$ and repeat until $\Delta = 0$.

When $\Delta = 1$, $G_f(1) = G_f$ contains every positive residual edge (note the **$\ge \Delta$** condition — using strict `>` would skip capacity-1 edges!).

---

## Proof of Correctness & $O(E^2 \log U)$ Bound

**Correctness:** In the final scaling phase ($\Delta = 1$), the algorithm runs standard Ford–Fulkerson until no edge with $c_f(u, v) \ge 1$ forms an augmenting path from $s$ to $t$. For integer capacities, every positive residual edge has $c_f \ge 1$, so no augmenting path exists in $G_f$ at termination — proving optimality by the **Max-Flow Min-Cut Theorem**.

**Time Complexity Proof:**
1. **Number of scaling phases ($U \ge 1$):** Starting from $\Delta = 2^{\lfloor \log_2 U \rfloor} \le U$ and halving each phase yields $\lfloor \log_2 U \rfloor + 1 = O(\log U)$ phases (if $U = 0$, the algorithm returns $0$ immediately).
2. **Augmentations per phase (via Weak Duality):** At the end of the previous phase (threshold $2\Delta$), no path in $G_f(2\Delta)$ connects $s$ to $t$. Let $S$ be the vertices reachable from $s$ in $G_f(2\Delta)$ and $T = V \setminus S$. Every residual edge crossing from $S$ to $T$ has remaining capacity $< 2\Delta$, so the residual cut capacity satisfies $c_f(S, T) < 2\Delta \cdot E$. By weak duality on the residual network, the remaining maximum flow satisfies $|f^*| - |f| \le c_f(S, T) < 2\Delta \cdot E$.
3. Because every augmentation in the current $\Delta$-phase increases $|f|$ by **at least $\Delta$**, fewer than $\frac{2\Delta \cdot E}{\Delta} = 2E$ augmentations can occur during the phase!
4. Each DFS takes $O(E)$ time $\implies$ $O(E^2)$ per phase $\times$ $O(\log U)$ phases = **$O(E^2 \log U)$** total time (and $O(E \log U)$ augmentations). $\blacksquare$

---

## Complexity

| Metric | Bound |
| :--- | :--- |
| **Time Complexity** | $O(E^2 \log U)$ (weakly polynomial; $U = \max$ edge capacity) |
| **Space Complexity** | $O(V + E)$ |

---

## Usage Guidance

**C++23 ([`capacity_scaling.hpp`](capacity_scaling.hpp)):**
```cpp
#include "algorithms/graphs/network_flow/capacity_scaling/capacity_scaling.hpp"
algo::graph::CapacityScaling cs(6);
cs.add_edge(0, 1, 16); cs.add_edge(0, 2, 10); cs.add_edge(1, 2, 1);
// ...
auto flow = cs.max_flow(0, 5); // 23
```

**Python 3 ([`capacity_scaling.py`](capacity_scaling.py)):**
```python
from capacity_scaling import CapacityScaling
cs = CapacityScaling(6)
cs.add_edge(0, 1, 16)
flow = cs.max_flow(0, 5)
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R CapacityScaling --output-on-failure
python -m unittest discover -s algorithms/graphs/network_flow/capacity_scaling
```

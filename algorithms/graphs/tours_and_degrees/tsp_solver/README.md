# Traveling Salesman Problem (Held–Karp Bitmask DP)

Finds the **exact minimum-cost Hamiltonian tour** starting and ending at `start` (for directed or undirected weighted graphs) in **$O(n^2 \cdot 2^{n-1})$** time with full tour reconstruction.

![TSP Held-Karp animation](animation.svg)

---

## Core Idea

Instead of enumerating all $(n-1)!$ cyclic permutations, Held–Karp observes that extending a simple path from `start` depends **only** on:
1. the set of cities already visited (`mask`), and
2. the current ending city `u`.

Let $\text{dp}[S][v]$ be the minimum cost of a simple path starting at `start`, visiting **exactly** the subset $S \subseteq \{0,\dots,n-1\}$ (with $\text{start} \in S$), and ending at $v \in S$:

$$\text{dp}[\{\text{start}\}][\text{start}] = 0, \qquad \text{dp}[S][v] = \min_{u \in S \setminus \{v\}} \Big(\text{dp}[S \setminus \{v\}][u] + w(u, v)\Big)$$

Equivalently, in forward bitmask DP form, each reachable state `(mask, u)` relaxes every unvisited neighbor $v \notin \text{mask}$ along edge $(u, v)$:

$$\text{dp}[\text{mask} \cup \{v\}][v] \leftarrow \min\Big(\text{dp}[\text{mask} \cup \{v\}][v],\ \text{dp}[\text{mask}][u] + w(u, v)\Big)$$

Finally, the optimal closed tour closes back to `start`:

$$\text{OPT} = \min_{u \neq \text{start}} \Big(\text{dp}[\text{ALL}][u] + w(u, \text{start})\Big)$$

---

## Proof of Optimality

**Base Case ($|S| = 1$):**
The only valid path starting at `start` and visiting $\{\text{start}\}$ is the trivial zero-edge path $(\text{start})$ with cost $0$, matching $\text{dp}[\{\text{start}\}][\text{start}] = 0$.

**Inductive Step ($|S| > 1$, Optimal Substructure):**
Suppose $P^* = (\text{start} \to \dots \to u \to v)$ is a minimum-cost simple path visiting subset $S$ and ending at $v \neq \text{start}$. Removing the final edge $(u, v)$ yields a simple path $P' = (\text{start} \to \dots \to u)$ visiting $S \setminus \{v\}$ and ending at $u$. If any strictly cheaper path $Q$ visited $S \setminus \{v\}$ ending at $u$, appending $(u, v)$ to $Q$ (safe because $v \notin S \setminus \{v\}$) would form a valid path for $(S, v)$ with cost $c(Q) + w(u, v) < c(P') + w(u, v) = c(P^*)$, contradicting the optimality of $P^*$.

Because every transition adds a vertex $v \notin \text{mask}$, `nmask = mask | (1 << v)` satisfies `nmask > mask`. Iterating `mask` in increasing integer order guarantees all subsets $S \setminus \{v\}$ are finalized before $S$. By induction on $|S|$ from $1$ to $n$, $\text{dp}[\text{ALL}][u]$ holds the exact minimum path cost over all $n$ vertices ending at $u$, and minimizing $\text{dp}[\text{ALL}][u] + w(u, \text{start})$ over all $u \neq \text{start}$ yields the global minimum-cost Hamiltonian tour.

---

## Complexity & Edge-Case Semantics

| Metric | Bound | Notes |
| :--- | :--- | :--- |
| **Time Complexity** | $O(n^2 \cdot 2^{n-1})$ | Iterates only masks containing `start` ($2^{n-1}$ masks); $O(1)$ when $n \le 1$. |
| **Space Complexity** | $O(n \cdot 2^n)$ | Flat `dp` and `parent` tables indexed by `(mask, u)` plus $O(n^2)$ adjacency matrix. |

- **Graph & Edge Handling:** Supports both undirected (`undirected = true`) and directed graphs, negative edge weights, parallel edges (keeps the minimum weight), and ignores self-loops (`u == v`).
- **Special Cases:** Returns `std::nullopt` / `None` when `num_vertices == 0` or no valid Hamiltonian cycle exists; returns cost `0` and tour `[start, start]` when `num_vertices == 1`.
- **Bounds & Overflow:** Supports `num_vertices <= 20` (throws `std::invalid_argument` / raises `ValueError` otherwise). Out-of-range vertex or `start` indices throw `std::out_of_range` / `IndexError`. C++ checks 64-bit signed additions and throws `std::overflow_error` instead of signed overflow UB.

---

## Usage Guidance

**C++23 ([`tsp_solver.hpp`](tsp_solver.hpp)):**
```cpp
#include "algorithms/graphs/tours_and_degrees/tsp_solver/tsp_solver.hpp"

auto res = algo::graph::solve_tsp(
    4,
    {{0, 1, 10}, {0, 2, 15}, {0, 3, 20}, {1, 2, 35}, {1, 3, 25}, {2, 3, 30}},
    /*start=*/0,
    /*undirected=*/true);
if (res.has_value()) {
    // res->min_cost == 80, res->tour == {0, 1, 3, 2, 0}
}
```

**Python 3 ([`tsp_solver.py`](tsp_solver.py)):**
```python
from tsp_solver import solve_tsp

res = solve_tsp(
    4,
    [(0, 1, 10), (0, 2, 15), (0, 3, 20), (1, 2, 35), (1, 3, 25), (2, 3, 30)],
    start=0,
    undirected=True,
)
if res is not None:
    # res.min_cost == 80, res.tour == [0, 1, 3, 2, 0]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R TspSolver --output-on-failure
python -m unittest discover -s algorithms/graphs/tours_and_degrees/tsp_solver
```

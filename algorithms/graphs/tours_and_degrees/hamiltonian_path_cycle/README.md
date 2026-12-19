# Hamiltonian Path & Cycle (Bitmask Dynamic Programming)

Counts and reconstructs **Hamiltonian paths** (visiting every vertex exactly once) and **simple Hamiltonian cycles** (returning to the starting vertex, $n \ge 3$) in **$O(n^2 \cdot 2^n)$** time instead of $O(n!)$ backtracking.

![Hamiltonian bitmask DP animation](animation.svg)

---

## Core Idea

Represent the set of already-visited vertices as an $n$-bit integer `mask` (bit $v$ is `1` iff vertex $v$ has been visited). Define:

$$\text{dp}[\text{mask}][u] = \text{number of simple paths visiting exactly the vertices in } \text{mask} \text{ and ending at } u$$

By the Markov property of simple paths, two partial paths that visit the **same vertex subset** `mask` and end at the **same vertex** $u$ share identical valid continuations. Merging them collapses up to $(|\text{mask}| - 1)!$ permutations into a single DP state.

---

## Proof of Correctness

1. **Input Normalization & Edge Cases:**
   - Self-loops $(u, u)$ cannot extend a simple path and are ignored; parallel undirected edges collapse into a single bit in `adj_mask[u]`, preventing double-counting.
   - For $n = 0$, no paths or cycles exist; for $n = 1$, there is exactly one trivial path `[0]` and no simple cycle.
2. **Base Case & Transition Bijection (Paths):**
   - Base case: every single-vertex mask `1 << u` has `dp[1 << u][u] = 1` representing the length-1 path `[u]`.
   - Inductive step: any simple path of size $k \ge 2$ visiting `mask'` and ending at $v$ has a unique penultimate vertex $u \in \text{mask}' \setminus \{v\}$ such that $(u, v) \in E$. Removing $v$ gives a bijection with simple paths visiting `mask = mask' ^ (1 << v)` ending at $u$. Summing `dp[mask][u]` over all neighbors $u$ into `dp[mask'][v]` counts every ordered Hamiltonian path exactly once.
   - Total ordered Hamiltonian paths equals $\sum_{u=0}^{n-1} \text{dp}[2^n - 1][u]$.
3. **Simple Undirected Hamiltonian Cycle ($n \ge 3$):**
   - A simple undirected cycle requires $n \ge 3$ distinct edges (so $n = 2$ with edge $(0, 1)$ is a path, never a cycle), and every vertex must have degree $\ge 2$.
   - Since any Hamiltonian cycle visits every vertex once, fix vertex `0` as its canonical anchor without loss of generality. Running reachability over odd masks (`mask & 1`, indexed compactly by `mask >> 1`) from `(mask = 1, u = 0)` finds a Hamiltonian cycle iff some $u \ne 0$ is reachable at `full_mask` with closing edge $(u, 0) \in E$.
4. **Overflow & Memory Guard ($n \le 20$):**
   - Enforcing $n \le 20$ bounds DP state space to $20 \cdot 2^{20}$ entries and guarantees `directed_path_count` $\le 20! \approx 2.43 \times 10^{18} < 2^{64} - 1$, preventing 64-bit unsigned overflow.

---

## Complexity

| Metric | Bound | Notes |
| :--- | :--- | :--- |
| **Time Complexity** | $O(n^2 \cdot 2^n)$ | Up to $n \cdot 2^n$ states, each iterating at most $n$ unvisited neighbors via `countr_zero` |
| **Space Complexity** | $O(n \cdot 2^n)$ | Flat `dp` and `parent` arrays ($2^{n-1} \cdot n$ entries for cycle reachability) |

---

## Usage Guidance

**C++23 ([`hamiltonian_path_cycle.hpp`](hamiltonian_path_cycle.hpp)):**
```cpp
#include "algorithms/graphs/tours_and_degrees/hamiltonian_path_cycle/hamiltonian_path_cycle.hpp"

const auto res = algo::graph::analyze_hamiltonian(4, {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {0, 2}});
// res.directed_path_count == 12, res.has_path == true, res.has_cycle == true
// res.sample_path  -> 4 vertices visiting 0..3 once
// res.sample_cycle -> 5 vertices starting and ending at 0
```

**Python 3 ([`hamiltonian_path_cycle.py`](hamiltonian_path_cycle.py)):**
```python
from hamiltonian_path_cycle import analyze_hamiltonian

res = analyze_hamiltonian(4, [(0, 1), (1, 2), (2, 3), (3, 0), (0, 2)])
# res.directed_path_count == 12, res.has_path == True, res.has_cycle == True
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R HamiltonianPathCycle --output-on-failure
python -m unittest discover -s algorithms/graphs/tours_and_degrees/hamiltonian_path_cycle
```

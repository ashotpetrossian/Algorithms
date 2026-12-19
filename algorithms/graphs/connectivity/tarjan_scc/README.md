# Tarjan's Strongly Connected Components (SCC)

Partitions any directed graph into its maximal **Strongly Connected Components** (subsets where every vertex can reach every other vertex) in a single **$O(V + E)$** iterative DFS pass.

![Tarjan SCC animation](animation.svg)

---

## Core Idea

An explicit iterative DFS assigns each newly discovered vertex `u` a timestamp `disc[u]` and pushes it onto an **active Tarjan stack** (`on_stack[u] = true`), initializing `low[u] = disc[u]`. Here `low[u]` tracks the smallest discovery time reachable from `u`'s DFS subtree using at most one back-edge or cross-edge **whose target is currently on the stack**.

When backtracking finishes at `u` and `low[u] == disc[u]`, `u` is the **root** of a maximal SCC: popping vertices off the Tarjan stack down to `u` emits the complete component. A final $O(V)$ bucket sweep emits each SCC sorted in ascending vertex-index order without an $O(V \log V)$ sort.

---

## Proof of Correctness

1. **White-Path Containment:** In any SCC $C$, let $r \in C$ be the first vertex of $C$ discovered by DFS. When $r$ is discovered, every vertex in $C \setminus \{r\}$ is unvisited and reachable from $r$ via a path lying entirely in $C$. By the White-Path Theorem, all of $C$ is discovered inside $r$'s DFS subtree before $r$ finishes.
2. **Popped-Component Invariant:** Whenever a component pops at a vertex $p$, no vertex in its subtree can reach any vertex $x$ still remaining on the stack (any such edge would visit an ancestor $x$ with $\text{disc}[x] < \text{disc}[p]$, forcing `low[p] <= disc[x] < disc[p]`). By induction on pop order, no already-popped vertex (`on_stack[z] == false`) can reach any vertex currently on the stack.
3. **Root Characterization (`low[u] == disc[u]`):**
   - **Root $r$:** Can `low[r] < disc[r]`? That would require an edge from $r$'s subtree to an on-stack vertex $x$ with $\text{disc}[x] < \text{disc}[r]$. Because $x$ is still on the stack while $r$ is active, $x$ is a DFS ancestor of $r$, so $x \rightsquigarrow r$ and $r \rightsquigarrow x$ — placing $x \in C$ with smaller discovery time than $r$, a contradiction. Thus `low[r] == disc[r]`.
   - **Non-root $w \in C \setminus \{r\}$:** Since $w \in C$, there is a path $w \rightsquigarrow r$ inside $C$. Take the first edge $(y, z)$ on this path whose source $y$ is in $w$'s DFS subtree and whose target $z$ is outside it. Because $z \in C$ can reach $r$ (still on the stack), the Popped-Component Invariant guarantees `on_stack[z] == true`, and since $z$ was already discovered outside $w$'s subtree, $\text{disc}[z] < \text{disc}[w]$. Hence `low[w] <= low[y] <= disc[z] < disc[w]`.
4. **Stack Isolation & Reverse Topological Order:** No non-root $w \in C$ pops before $r$, while every nested SCC $C'$ reachable from $C$ finishes and pops before $r$ finishes. Consequently, when `low[r] == disc[r]` holds, the stack suffix down to $r$ is *precisely* $C$, and SCCs are emitted in exact **reverse topological order** of the condensation DAG.

---

## Complexity

| Metric | Bound | Notes |
| :--- | :--- | :--- |
| **Time Complexity** | $O(V + E)$ | Single iterative DFS pass plus an $O(V)$ bucket sweep to sort every SCC internally |
| **Space Complexity** | $O(V + E)$ | Adjacency list $O(V + E)$ plus $O(V)$ auxiliary arrays and iterative stacks |

---

## Usage Guidance

**C++23 ([`tarjan_scc.hpp`](tarjan_scc.hpp)):**
```cpp
#include "algorithms/graphs/connectivity/tarjan_scc/tarjan_scc.hpp"

// Returns {{5}, {3, 4}, {0, 1, 2}}; throws std::out_of_range on invalid vertex indices.
auto sccs = algo::graph::tarjan_scc(6, {{0,1},{1,2},{2,0},{2,3},{3,4},{4,3},{4,5}});
```

**Python 3 ([`tarjan_scc.py`](tarjan_scc.py)):**
```python
from tarjan_scc import tarjan_scc

# Returns [[5], [3, 4], [0, 1, 2]]; raises ValueError if V < 0 or IndexError on invalid indices.
sccs = tarjan_scc(6, [(0, 1), (1, 2), (2, 0), (2, 3), (3, 4), (4, 3), (4, 5)])
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R TarjanScc --output-on-failure
python -m unittest discover -s algorithms/graphs/connectivity/tarjan_scc
```

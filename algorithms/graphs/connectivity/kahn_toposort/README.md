# Kahn's Algorithm (BFS Topological Sort & Cycle Detection)

Computes a **topological ordering** of a Directed Acyclic Graph (DAG) — or proves that a directed cycle prevents any valid ordering — in **$O(V + E)$** time and **$O(V + E)$** space.

![Kahn topological sort animation](animation.svg)

---

## Intuition & Algorithm

Think of each directed edge $u \to v$ as a prerequisite: task $u$ must finish before task $v$ can start. The **in-degree** `indegree[v]` counts how many unfinished prerequisites $v$ still has.

1. **Initialize:** Build the adjacency list `adj` and compute `indegree[v]` for every vertex $v \in \{0, \dots, V - 1\}$. Push all vertices with `indegree == 0` (no prerequisites) into a FIFO ready queue.
2. **Peel layer-by-layer:** While the queue is non-empty, pop vertex $u$ and append it to `order`. Remove $u$'s outgoing edges virtually by decrementing `indegree[v]` for each $(u, v) \in E$. Whenever `indegree[v]` hits `0`, all prerequisites of $v$ are done, so enqueue $v$.
3. **Verify completeness:** If `order.size() == V`, return `order`; otherwise return empty (`std::nullopt` / `None`) because a directed cycle trapped the remaining vertices.

---

## Proof of Correctness

1. **Valid Ordering (Soundness):**
   Each vertex $v$ enters the queue if and only if its remaining in-degree reaches `0` (initially if it has no incoming edges, or immediately after its final incoming edge $(u, v)$ is processed). Since a vertex is appended to `order` only after being popped from the queue, every predecessor $u$ with edge $(u, v) \in E$ is emitted strictly before $v$:
   $$\forall (u, v) \in E,\quad \text{pos}[u] < \text{pos}[v].$$
   Furthermore, `indegree[v]` equals the exact number of incoming edges into $v$ and each vertex is popped at most once, so `indegree[v]` can drop to `0` at most once and every vertex enters `order` at most once.

2. **Completeness & Cycle Equivalence (`|order| == V` $\iff$ DAG):**
   - **($\Rightarrow$) If `|order| == V`, the graph is a DAG:** Every edge $(u, v)$ strictly increases position ($\text{pos}[u] < \text{pos}[v]$). Any directed walk $v_0 \to v_1 \to \dots \to v_k$ satisfies $\text{pos}[v_0] < \text{pos}[v_1] < \dots < \text{pos}[v_k]$, so no vertex can repeat and no directed cycle exists.
   - **($\Leftarrow$) If the graph is a DAG, `|order| == V`:** Suppose for contradiction that the queue empties while the set of unvisited vertices $R = V \setminus \text{order}$ is non-empty. Every edge from a visited vertex into $R$ already decremented the target's `indegree`, so any vertex $x \in R$ still having `indegree[x] >= 1` must have at least one predecessor $p \in R$. Starting from any $x_0 \in R$ and repeatedly stepping backward to an unvisited predecessor in $R$ generates an infinite sequence inside the finite set $R$. By the pigeonhole principle a vertex repeats, yielding a directed cycle — contradicting the DAG assumption. Thus $R = \emptyset$.

---

## Complexity

| Metric | Bound | Rationale |
| :--- | :--- | :--- |
| **Time Complexity** | $O(V + E)$ | Building `adj` and `indegree` takes $O(V + E)$; each vertex is enqueued/popped at most once ($O(V)$) and each directed edge is relaxed at most once ($O(E)$). |
| **Space Complexity** | $O(V + E)$ | Storing `adj` takes $O(V + E)$, while `indegree`, the ready queue, and `order` take $O(V)$ (iterative BFS also avoids recursion stack overflow on deep graphs). |

---

## Usage Guidance

**C++23 ([`kahn_toposort.hpp`](kahn_toposort.hpp)):**
```cpp
#include "algorithms/graphs/connectivity/kahn_toposort/kahn_toposort.hpp"

// DAG -> std::optional<std::vector<std::size_t>> containing {0, 1, 3, 2, 4}
auto order = algo::graph::kahn_toposort(5, {{0, 2}, {0, 3}, {1, 2}, {2, 4}, {3, 4}});

// Cycle -> std::nullopt; out-of-range vertex index -> throws std::out_of_range
auto cycle = algo::graph::kahn_toposort(3, {{0, 1}, {1, 2}, {2, 0}});
```

**Python 3 ([`kahn_toposort.py`](kahn_toposort.py)):**
```python
from kahn_toposort import kahn_toposort

order = kahn_toposort(5, [(0, 2), (0, 3), (1, 2), (2, 4), (3, 4)])  # [0, 1, 3, 2, 4]
cycle = kahn_toposort(3, [(0, 1), (1, 2), (2, 0)])                  # None
```
*(Raises `ValueError` if `num_vertices < 0`, and `IndexError` if any edge endpoint lies outside `[0, num_vertices)`.)*

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R KahnToposort --output-on-failure
python -m unittest discover -s algorithms/graphs/connectivity/kahn_toposort
```

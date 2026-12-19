"""Iterative Tarjan's Strongly Connected Components (SCC) algorithm in O(V + E)."""

from __future__ import annotations

from collections.abc import Iterable


def tarjan_scc(num_vertices: int, directed_edges: Iterable[tuple[int, int]]) -> list[list[int]]:
    """Return all SCCs (each sorted ascending) in reverse topological order of the condensation DAG."""
    if num_vertices < 0:
        raise ValueError("num_vertices must be non-negative")

    adj: list[list[int]] = [[] for _ in range(num_vertices)]
    for u, v in directed_edges:
        if not (0 <= u < num_vertices and 0 <= v < num_vertices):
            raise IndexError("vertex index out of range")
        adj[u].append(v)

    disc = [-1] * num_vertices
    low = [0] * num_vertices
    on_stack = [False] * num_vertices
    comp_id = [0] * num_vertices
    t_stack: list[int] = []
    call_stack: list[list[int]] = []
    num_sccs = 0
    timer = 0

    for start in range(num_vertices):
        if disc[start] != -1:
            continue

        disc[start] = low[start] = timer
        timer += 1
        t_stack.append(start)
        on_stack[start] = True
        call_stack.append([start, 0])

        while call_stack:
            frame = call_stack[-1]
            u, idx = frame[0], frame[1]
            if idx < len(adj[u]):
                frame[1] = idx + 1
                v = adj[u][idx]
                if disc[v] == -1:
                    disc[v] = low[v] = timer
                    timer += 1
                    t_stack.append(v)
                    on_stack[v] = True
                    call_stack.append([v, 0])
                elif on_stack[v]:
                    low[u] = min(low[u], disc[v])
            else:
                call_stack.pop()
                if call_stack:
                    p = call_stack[-1][0]
                    low[p] = min(low[p], low[u])
                if low[u] == disc[u]:
                    cid = num_sccs
                    num_sccs += 1
                    while True:
                        w = t_stack.pop()
                        on_stack[w] = False
                        comp_id[w] = cid
                        if w == u:
                            break

    # Bucket vertices in ascending index order so every SCC is sorted in O(V) total time.
    sccs: list[list[int]] = [[] for _ in range(num_sccs)]
    for v in range(num_vertices):
        sccs[comp_id[v]].append(v)

    return sccs

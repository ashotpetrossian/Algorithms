"""Iterative Tarjan DFS for finding Bridges (Cut Edges) in undirected multigraphs in O(V + E)."""

from __future__ import annotations

from collections.abc import Iterable


def find_bridges(num_vertices: int, edges: Iterable[tuple[int, int]]) -> list[tuple[int, int]]:
    """Return sorted list of bridges (u, v) with u < v. Handles parallel edges correctly."""
    if num_vertices < 0:
        raise ValueError("num_vertices must be non-negative")

    adj: list[list[tuple[int, int]]] = [[] for _ in range(num_vertices)]
    for eid, (u, v) in enumerate(edges):
        if not (0 <= u < num_vertices and 0 <= v < num_vertices):
            raise IndexError("vertex index out of range")
        if u == v:
            continue
        adj[u].append((v, eid))
        adj[v].append((u, eid))

    disc = [-1] * num_vertices
    low = [0] * num_vertices
    parent = [-1] * num_vertices
    parent_edge = [-1] * num_vertices
    bridges: list[tuple[int, int]] = []
    timer = 0
    stack: list[list[int]] = []

    for start in range(num_vertices):
        if disc[start] != -1:
            continue
        disc[start] = low[start] = timer
        timer += 1
        stack.append([start, 0])

        while stack:
            frame = stack[-1]
            u, idx = frame[0], frame[1]
            if idx < len(adj[u]):
                frame[1] = idx + 1
                v, eid = adj[u][idx]
                if eid == parent_edge[u]:
                    continue
                if disc[v] == -1:
                    parent[v] = u
                    parent_edge[v] = eid
                    disc[v] = low[v] = timer
                    timer += 1
                    stack.append([v, 0])
                else:
                    low[u] = min(low[u], disc[v])
            else:
                stack.pop()
                p = parent[u]
                if p != -1:
                    low[p] = min(low[p], low[u])
                    if low[u] > disc[p]:
                        bridges.append((min(p, u), max(p, u)))

    bridges.sort()
    return bridges

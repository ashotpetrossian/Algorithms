"""Kahn's BFS Topological Sort with Cycle Detection in O(V + E)."""

from __future__ import annotations

from collections import deque
from collections.abc import Iterable
from typing import Optional


def kahn_toposort(
    num_vertices: int,
    directed_edges: Iterable[tuple[int, int]],
) -> Optional[list[int]]:
    """Return a valid topological ordering if the graph is a DAG, or None if a cycle exists."""
    if num_vertices < 0:
        raise ValueError("num_vertices must be non-negative")

    adj: list[list[int]] = [[] for _ in range(num_vertices)]
    indegree = [0] * num_vertices
    for u, v in directed_edges:
        if not (0 <= u < num_vertices and 0 <= v < num_vertices):
            raise IndexError("vertex index out of range")
        adj[u].append(v)
        indegree[v] += 1

    ready = deque(u for u in range(num_vertices) if indegree[u] == 0)
    order: list[int] = []
    while ready:
        u = ready.popleft()
        order.append(u)
        for v in adj[u]:
            indegree[v] -= 1
            if indegree[v] == 0:
                ready.append(v)

    return order if len(order) == num_vertices else None

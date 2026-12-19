"""Iterative Tarjan DFS for finding Articulation Points (Cut Vertices) in O(V + E)."""

from __future__ import annotations

from collections.abc import Iterable


def find_articulation_points(num_vertices: int, edges: Iterable[tuple[int, int]]) -> list[int]:
    """Return sorted list of unique articulation points in an undirected graph."""
    if num_vertices < 0:
        raise ValueError("num_vertices must be non-negative")

    adj: list[list[int]] = [[] for _ in range(num_vertices)]
    for u, v in edges:
        if not (0 <= u < num_vertices and 0 <= v < num_vertices):
            raise IndexError("vertex index out of range")
        if u == v:
            continue  # Self-loops cannot affect vertex connectivity.
        adj[u].append(v)
        adj[v].append(u)

    disc = [-1] * num_vertices
    low = [0] * num_vertices
    parent = [-1] * num_vertices
    children = [0] * num_vertices
    is_art = [False] * num_vertices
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
                v = adj[u][idx]
                if disc[v] == -1:
                    parent[v] = u
                    children[u] += 1
                    disc[v] = low[v] = timer
                    timer += 1
                    stack.append([v, 0])
                elif v != parent[u]:
                    # Use disc[v] (not low[v]) so a back-edge to a cut vertex does not bypass it.
                    low[u] = min(low[u], disc[v])
            else:
                stack.pop()
                p = parent[u]
                if p != -1:
                    low[p] = min(low[p], low[u])
                    if parent[p] != -1 and low[u] >= disc[p]:
                        is_art[p] = True
                elif children[u] > 1:
                    # DFS root is a cut vertex iff it has at least two independent tree children.
                    is_art[u] = True

    return [u for u in range(num_vertices) if is_art[u]]

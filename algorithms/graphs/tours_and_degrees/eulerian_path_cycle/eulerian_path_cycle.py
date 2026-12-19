"""Iterative Hierholzer's Algorithm for Directed Eulerian Path & Cycle in O(V + E)."""

from __future__ import annotations

from collections.abc import Sequence
from dataclasses import dataclass
from typing import Optional


@dataclass(frozen=True)
class EulerianResult:
    is_cycle: bool
    vertices: list[int]


def find_directed_eulerian_path(
    num_vertices: int, directed_edges: Sequence[tuple[int, int]]
) -> Optional[EulerianResult]:
    """Return an Eulerian path/cycle using every directed edge exactly once, or None."""
    if num_vertices < 0:
        raise ValueError("num_vertices must be non-negative")
    if not directed_edges:
        return EulerianResult(True, [] if num_vertices == 0 else [0])

    in_deg = [0] * num_vertices
    out_deg = [0] * num_vertices

    for u, v in directed_edges:
        if not (0 <= u < num_vertices and 0 <= v < num_vertices):
            raise IndexError("vertex index out of range")
        out_deg[u] += 1
        in_deg[v] += 1

    start_candidates = 0
    end_candidates = 0
    start_node = -1

    for u in range(num_vertices):
        if out_deg[u] == in_deg[u] + 1:
            start_candidates += 1
            start_node = u
        elif in_deg[u] == out_deg[u] + 1:
            end_candidates += 1
        elif in_deg[u] != out_deg[u]:
            return None

    if not ((start_candidates == 0 and end_candidates == 0) or
            (start_candidates == 1 and end_candidates == 1)):
        return None

    is_cycle = start_candidates == 0
    if start_node == -1:
        start_node = next(u for u in range(num_vertices) if out_deg[u] > 0)

    adj: list[list[int]] = [[] for _ in range(num_vertices)]
    for u, v in directed_edges:
        adj[u].append(v)

    stack = [start_node]
    trail: list[int] = []
    while stack:
        u = stack[-1]
        if adj[u]:
            stack.append(adj[u].pop())
        else:
            trail.append(stack.pop())

    if len(trail) != len(directed_edges) + 1:
        return None

    trail.reverse()
    return EulerianResult(is_cycle=is_cycle, vertices=trail)

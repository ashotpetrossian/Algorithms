"""Dijkstra's Single-Source Shortest Paths algorithm in O((V + E) log V) time."""

from __future__ import annotations

import heapq
import math
from dataclasses import dataclass
from typing import Optional, Sequence


@dataclass(frozen=True)
class DijkstraResult:
    """Shortest-path distances and predecessor tree returned by `dijkstra`."""

    source: int
    distances: list[float]
    parent: list[Optional[int]]

    def is_reachable(self, target: int) -> bool:
        """Return True iff `target` is reachable from `source`."""
        if not (0 <= target < len(self.distances)):
            raise IndexError("target vertex out of range")
        return not math.isinf(self.distances[target])

    def reconstruct_path(self, target: int) -> Optional[list[int]]:
        """Reconstruct a shortest path from `source` to `target`, or None if unreachable."""
        if not (0 <= target < len(self.distances)):
            raise IndexError("target vertex out of range")
        if len(self.parent) != len(self.distances):
            raise ValueError("parent size mismatch")
        if math.isinf(self.distances[target]):
            return None
        path: list[int] = []
        cur: Optional[int] = target
        while cur is not None:
            if not (0 <= cur < len(self.parent)) or len(path) >= len(self.distances):
                raise ValueError("invalid parent chain")
            path.append(cur)
            if cur == self.source:
                break
            cur = self.parent[cur]
        if not path or path[-1] != self.source:
            raise ValueError("path does not reach source")
        path.reverse()
        return path


def dijkstra(
    num_vertices: int,
    edges: Sequence[tuple[int, int, int]],
    source: int,
    directed: bool = True,
) -> DijkstraResult:
    """Compute shortest-path distances and predecessors from `source`.

    Raises:
        ValueError: if `num_vertices < 0` or any edge weight is negative.
        IndexError: if `source` or any edge endpoint is outside `[0, num_vertices)`.
    """
    if num_vertices < 0:
        raise ValueError("num_vertices must be non-negative")
    if not (0 <= source < num_vertices):
        raise IndexError("source vertex out of range")

    adj: list[list[tuple[int, int]]] = [[] for _ in range(num_vertices)]
    for u, v, w in edges:
        if not (0 <= u < num_vertices and 0 <= v < num_vertices):
            raise IndexError("edge vertex out of range")
        if not (w >= 0):
            raise ValueError("negative edge weights are not allowed")
        adj[u].append((v, w))
        if not directed and u != v:
            adj[v].append((u, w))

    dist: list[float] = [math.inf] * num_vertices
    parent: list[Optional[int]] = [None] * num_vertices
    dist[source] = 0

    pq: list[tuple[float, int]] = [(0, source)]
    while pq:
        d, u = heapq.heappop(pq)
        if d > dist[u]:
            continue
        for v, w in adj[u]:
            nd = d + w
            if nd < dist[v]:
                dist[v] = nd
                parent[v] = u
                heapq.heappush(pq, (nd, v))

    return DijkstraResult(source=source, distances=dist, parent=parent)

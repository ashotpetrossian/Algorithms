"""Floyd-Warshall All-Pairs Shortest Paths with Negative-Cycle Propagation in O(V^3)."""

from __future__ import annotations

from collections.abc import Iterable
from dataclasses import dataclass
from enum import Enum
import math
from typing import Optional


class PathStatus(Enum):
    FOUND = "found"
    UNREACHABLE = "unreachable"
    NEGATIVE_CYCLE = "negative_cycle"


@dataclass(frozen=True)
class ReconstructedPath:
    status: PathStatus
    distance: float
    vertices: list[int]


class FloydWarshall:
    """Computes all-pairs shortest paths and propagates negative cycles safely."""

    def __init__(self, num_vertices: int, edges: Iterable[tuple[int, int, float]]) -> None:
        if num_vertices < 0:
            raise ValueError("num_vertices must be non-negative")
        self.n = num_vertices
        self.has_negative_cycle = False
        self.dist: list[list[float]] = [[math.inf] * num_vertices for _ in range(num_vertices)]
        self.nxt: list[list[Optional[int]]] = [[None] * num_vertices for _ in range(num_vertices)]

        for i in range(num_vertices):
            self.dist[i][i] = 0
            self.nxt[i][i] = i

        for u, v, w in edges:
            if not (0 <= u < num_vertices and 0 <= v < num_vertices):
                raise IndexError("vertex index out of range")
            if isinstance(w, float) and not math.isfinite(w):
                raise ValueError("edge weight must be finite")
            if w < self.dist[u][v]:
                self.dist[u][v] = w
                self.nxt[u][v] = v

        self._solve()

    @property
    def num_vertices(self) -> int:
        return self.n

    def distance(self, u: int, v: int) -> float:
        self._check(u)
        self._check(v)
        return self.dist[u][v]

    def reconstruct_path(self, u: int, v: int) -> ReconstructedPath:
        self._check(u)
        self._check(v)
        d = self.dist[u][v]
        if d == math.inf:
            return ReconstructedPath(PathStatus.UNREACHABLE, math.inf, [])
        if d == -math.inf:
            return ReconstructedPath(PathStatus.NEGATIVE_CYCLE, -math.inf, [])

        path = [u]
        cur = u
        for _ in range(self.n):
            if cur == v:
                return ReconstructedPath(PathStatus.FOUND, d, path)
            nxt = self.nxt[cur][v]
            if nxt is None or self.dist[nxt][v] == -math.inf:
                return ReconstructedPath(PathStatus.NEGATIVE_CYCLE, -math.inf, [])
            cur = nxt
            path.append(cur)
        return ReconstructedPath(PathStatus.NEGATIVE_CYCLE, -math.inf, [])

    def _solve(self) -> None:
        for k in range(self.n):
            for i in range(self.n):
                if self.dist[i][k] == math.inf:
                    continue
                for j in range(self.n):
                    if self.dist[k][j] == math.inf:
                        continue
                    cand = self.dist[i][k] + self.dist[k][j]
                    if cand < self.dist[i][j]:
                        self.dist[i][j] = cand
                        self.nxt[i][j] = self.nxt[i][k]

        for k in range(self.n):
            if self.dist[k][k] < 0:
                self.has_negative_cycle = True
                for i in range(self.n):
                    if self.dist[i][k] == math.inf:
                        continue
                    for j in range(self.n):
                        if self.dist[k][j] == math.inf:
                            continue
                        self.dist[i][j] = -math.inf
                        self.nxt[i][j] = None

    def _check(self, u: int) -> None:
        if not (0 <= u < self.n):
            raise IndexError("vertex index out of range")

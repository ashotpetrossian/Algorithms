"""A* Best-First Shortest Path Search (general weighted graph and 2D grid)."""

from __future__ import annotations

import heapq
import math
from dataclasses import dataclass
from typing import Callable, Optional, Sequence


@dataclass(frozen=True)
class AStarResult:
    cost: int
    path: list[int]
    expanded_nodes: int


@dataclass(frozen=True)
class AStarGridResult:
    cost: int
    path: list[tuple[int, int]]
    expanded_nodes: int


def astar_search(
    num_vertices: int,
    edges: Sequence[tuple[int, int, int]],
    source: int,
    target: int,
    heuristic: Callable[[int], int],
    directed: bool = True,
) -> Optional[AStarResult]:
    """Find a minimum-cost path from `source` to `target` using A* search.

    Prioritizes vertices by `(f = g + h, h, g, vertex)` and supports node
    re-opening so any non-negative admissible heuristic yields an optimal path.
    Raises `IndexError` on out-of-range vertices and `ValueError` on negative
    counts, edge weights, or heuristic values.
    """
    if num_vertices < 0:
        raise ValueError("num_vertices must be non-negative")
    if not (0 <= source < num_vertices and 0 <= target < num_vertices):
        raise IndexError("source or target vertex out of range")

    adj: list[list[tuple[int, int]]] = [[] for _ in range(num_vertices)]
    for u, v, w in edges:
        if not (0 <= u < num_vertices and 0 <= v < num_vertices):
            raise IndexError("edge vertex out of range")
        if w < 0:
            raise ValueError("negative edge weights are not allowed")
        adj[u].append((v, w))
        if not directed and u != v:
            adj[v].append((u, w))

    def eval_h(v: int) -> int:
        hv = heuristic(v)
        if hv < 0:
            raise ValueError("heuristic value must be non-negative")
        return hv

    g_score: list[float] = [math.inf] * num_vertices
    parent: list[Optional[int]] = [None] * num_vertices
    g_score[source] = 0

    h0 = eval_h(source)
    open_heap: list[tuple[int, int, int, int]] = [(h0, h0, 0, source)]
    expanded = 0

    while open_heap:
        _, _, g, u = heapq.heappop(open_heap)
        if g > g_score[u]:
            continue
        expanded += 1

        if u == target:
            path: list[int] = []
            cur: Optional[int] = target
            while cur is not None:
                path.append(cur)
                if cur == source:
                    break
                cur = parent[cur]
            path.reverse()
            return AStarResult(cost=g, path=path, expanded_nodes=expanded)

        for v, w in adj[u]:
            new_g = g + w
            if new_g < g_score[v]:
                g_score[v] = new_g
                parent[v] = u
                hv = eval_h(v)
                heapq.heappush(open_heap, (new_g + hv, hv, new_g, v))

    return None


def astar_grid(
    grid: Sequence[Sequence[int]],
    start: tuple[int, int],
    goal: tuple[int, int],
) -> Optional[AStarGridResult]:
    """4-directional shortest path on a 2D binary grid (0 = walkable, non-zero = wall)."""
    if not grid or not grid[0]:
        raise ValueError("grid must be non-empty")
    rows = len(grid)
    cols = len(grid[0])
    if any(len(row) != cols for row in grid):
        raise ValueError("jagged grid rows are not allowed")

    sr, sc = start
    gr, gc = goal
    if not (0 <= sr < rows and 0 <= sc < cols and 0 <= gr < rows and 0 <= gc < cols):
        raise IndexError("start or goal position out of range")
    if grid[sr][sc] != 0 or grid[gr][gc] != 0:
        return None

    def manhattan(r: int, c: int) -> int:
        return abs(r - gr) + abs(c - gc)

    g_score: dict[tuple[int, int], int] = {start: 0}
    parent: dict[tuple[int, int], Optional[tuple[int, int]]] = {start: None}
    h0 = manhattan(sr, sc)
    open_heap: list[tuple[int, int, int, int, int]] = [(h0, h0, 0, sr, sc)]
    expanded = 0

    while open_heap:
        _, _, g, r, c = heapq.heappop(open_heap)
        if g > g_score.get((r, c), math.inf):
            continue
        expanded += 1

        if (r, c) == goal:
            path: list[tuple[int, int]] = []
            cur: Optional[tuple[int, int]] = goal
            while cur is not None:
                path.append(cur)
                if cur == start:
                    break
                cur = parent[cur]
            path.reverse()
            return AStarGridResult(cost=g, path=path, expanded_nodes=expanded)

        for dr, dc in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            nr, nc = r + dr, c + dc
            if 0 <= nr < rows and 0 <= nc < cols and grid[nr][nc] == 0:
                new_g = g + 1
                if new_g < g_score.get((nr, nc), math.inf):
                    g_score[(nr, nc)] = new_g
                    parent[(nr, nc)] = (r, c)
                    hv = manhattan(nr, nc)
                    heapq.heappush(open_heap, (new_g + hv, hv, new_g, nr, nc))

    return None

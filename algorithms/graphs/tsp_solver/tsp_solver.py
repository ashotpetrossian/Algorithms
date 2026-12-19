"""Exact Held-Karp Bitmask DP Traveling Salesman Problem (TSP) Solver in O(n^2 * 2^(n-1))."""

from __future__ import annotations

from collections.abc import Iterable
from dataclasses import dataclass
from typing import Optional


@dataclass(frozen=True)
class TspResult:
    min_cost: int
    tour: list[int]


def solve_tsp(
    num_vertices: int,
    edges: Iterable[tuple[int, int, int]],
    start: int = 0,
    undirected: bool = True,
) -> Optional[TspResult]:
    """Find minimum-cost Hamiltonian tour starting/ending at `start`, or None if impossible."""
    if num_vertices == 0:
        for _ in edges:
            raise IndexError("edge vertex out of range")
        return None
    if num_vertices < 0 or num_vertices > 20:
        raise ValueError("num_vertices must be in [0, 20]")
    if not (0 <= start < num_vertices):
        raise IndexError("start vertex out of range")

    cost: list[list[Optional[int]]] = [[None] * num_vertices for _ in range(num_vertices)]
    for u, v, w in edges:
        if not (0 <= u < num_vertices and 0 <= v < num_vertices):
            raise IndexError("edge vertex out of range")
        if u == v:
            continue
        cur_uv = cost[u][v]
        if cur_uv is None or w < cur_uv:
            cost[u][v] = w
        if undirected:
            cur_vu = cost[v][u]
            if cur_vu is None or w < cur_vu:
                cost[v][u] = w

    if num_vertices == 1:
        return TspResult(0, [start, start])

    total_masks = 1 << num_vertices
    full_mask = total_masks - 1
    start_bit = 1 << start

    dp: list[list[Optional[int]]] = [[None] * num_vertices for _ in range(total_masks)]
    parent = [[-1] * num_vertices for _ in range(total_masks)]
    dp[start_bit][start] = 0

    for mask in range(start_bit, total_masks):
        if (mask & start_bit) == 0:
            continue
        row = dp[mask]
        for u in range(num_vertices):
            cur = row[u]
            if cur is None:
                continue
            cost_u = cost[u]
            for v in range(num_vertices):
                w = cost_u[v]
                if (mask & (1 << v)) or w is None:
                    continue
                nmask = mask | (1 << v)
                cand = cur + w
                prev_best = dp[nmask][v]
                if prev_best is None or cand < prev_best:
                    dp[nmask][v] = cand
                    parent[nmask][v] = u

    best_cost: Optional[int] = None
    best_last = -1
    full_row = dp[full_mask]
    for u in range(num_vertices):
        if u == start:
            continue
        path_cost = full_row[u]
        close_w = cost[u][start]
        if path_cost is None or close_w is None:
            continue
        total = path_cost + close_w
        if best_cost is None or total < best_cost:
            best_cost = total
            best_last = u

    if best_cost is None:
        return None

    tour: list[int] = []
    mask, cur_v = full_mask, best_last
    while cur_v != -1:
        tour.append(cur_v)
        prev = parent[mask][cur_v]
        mask ^= 1 << cur_v
        cur_v = prev
    tour.reverse()
    tour.append(start)
    return TspResult(best_cost, tour)

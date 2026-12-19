"""Exact Bitmask DP solver for Undirected Hamiltonian Path & Cycle in O(n^2 * 2^n)."""

from __future__ import annotations

from dataclasses import dataclass, field


@dataclass
class HamiltonianSummary:
    directed_path_count: int = 0
    has_path: bool = False
    has_cycle: bool = False
    sample_path: list[int] = field(default_factory=list)
    sample_cycle: list[int] = field(default_factory=list)


def _reconstruct_path(
    end_vertex: int,
    full_mask: int,
    parent_table: list[list[int]],
    mask_shift: int = 0,
) -> list[int]:
    """Reconstruct a Hamiltonian path backwards from `end_vertex` at `full_mask`."""
    path: list[int] = []
    mask = full_mask
    cur = end_vertex
    while cur >= 0:
        path.append(cur)
        prev = parent_table[mask >> mask_shift][cur]
        mask ^= 1 << cur
        cur = prev
    path.reverse()
    return path


def analyze_hamiltonian(num_vertices: int, undirected_edges: list[tuple[int, int]]) -> HamiltonianSummary:
    """Count & reconstruct Hamiltonian paths and simple cycles (n >= 3) via Bitmask DP."""
    if num_vertices < 0 or num_vertices > 20:
        raise ValueError("num_vertices must be in [0, 20]")
    if num_vertices == 0:
        if undirected_edges:
            raise IndexError("vertex index out of range")
        return HamiltonianSummary()
    if num_vertices == 1:
        for u, v in undirected_edges:
            if u != 0 or v != 0:
                raise IndexError("vertex index out of range")
        return HamiltonianSummary(directed_path_count=1, has_path=True, has_cycle=False, sample_path=[0])

    adj_mask = [0] * num_vertices
    for u, v in undirected_edges:
        if not (0 <= u < num_vertices and 0 <= v < num_vertices):
            raise IndexError("vertex index out of range")
        if u == v:
            continue
        adj_mask[u] |= 1 << v
        adj_mask[v] |= 1 << u

    total_masks = 1 << num_vertices
    full_mask = total_masks - 1
    dp = [[0] * num_vertices for _ in range(total_masks)]
    parent = [[-1] * num_vertices for _ in range(total_masks)]

    for u in range(num_vertices):
        dp[1 << u][u] = 1

    for mask in range(1, full_mask):
        row = dp[mask]
        unvisited_mask = ~mask
        for u in range(num_vertices):
            ways = row[u]
            if ways == 0:
                continue
            nexts = adj_mask[u] & unvisited_mask
            while nexts:
                lsb = nexts & -nexts
                v = lsb.bit_length() - 1
                nexts ^= lsb
                nmask = mask | lsb
                if dp[nmask][v] == 0:
                    parent[nmask][v] = u
                dp[nmask][v] += ways

    res = HamiltonianSummary()
    path_end = -1
    for u in range(num_vertices):
        res.directed_path_count += dp[full_mask][u]
        if dp[full_mask][u] > 0 and path_end == -1:
            path_end = u

    if path_end != -1:
        res.has_path = True
        res.sample_path = _reconstruct_path(path_end, full_mask, parent, mask_shift=0)

    min_degree_two = num_vertices >= 3 and all((m & (m - 1)) != 0 for m in adj_mask)
    if min_degree_two and res.has_path:
        unvisited, root = -1, -2
        half_masks = total_masks >> 1  # only odd masks (bit 0 set)
        cyc_par = [[unvisited] * num_vertices for _ in range(half_masks)]
        cyc_par[0][0] = root
        for mask in range(1, full_mask, 2):
            row_idx = mask >> 1
            unvisited_mask = ~mask
            for u in range(num_vertices):
                if cyc_par[row_idx][u] == unvisited:
                    continue
                nexts = adj_mask[u] & unvisited_mask
                while nexts:
                    lsb = nexts & -nexts
                    v = lsb.bit_length() - 1
                    nexts ^= lsb
                    nidx = (mask | lsb) >> 1
                    if cyc_par[nidx][v] == unvisited:
                        cyc_par[nidx][v] = u

        cyc_full_row = cyc_par[full_mask >> 1]
        for u in range(1, num_vertices):
            if cyc_full_row[u] != unvisited and (adj_mask[u] & 1):
                res.has_cycle = True
                res.sample_cycle = _reconstruct_path(u, full_mask, cyc_par, mask_shift=1)
                res.sample_cycle.append(0)
                break

    return res

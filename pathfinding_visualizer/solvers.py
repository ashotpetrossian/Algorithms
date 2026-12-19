"""Step-by-step A* and Dijkstra grid solvers with live telemetry for the visualizer."""

from __future__ import annotations

import heapq
import math
import time
from dataclasses import dataclass
from typing import Generator, Optional, Sequence

Pos = tuple[int, int]
# Matches algorithms/graphs/shortest_paths/astar/astar.py 4-directional neighbor order (Up, Down, Left, Right).
DIRS: tuple[Pos, ...] = ((-1, 0), (1, 0), (0, -1), (0, 1))


@dataclass(frozen=True)
class StepEvent:
    """Single atomic visual step yielded by a pathfinding solver."""

    kind: str  # "expand" | "found" | "no_path"
    step_index: int
    cell: Optional[Pos]
    g: int
    h: int
    f: int
    pushed: tuple[tuple[int, int, int, int], ...]  # (row, col, g, h)
    expanded_count: int
    frontier_size: int
    peak_frontier: int
    stale_skipped: int
    path: tuple[Pos, ...] = ()
    message: str = ""


@dataclass(frozen=True)
class SolverSummary:
    """Final metrics recorded for side-by-side A* vs Dijkstra comparison."""

    algorithm: str
    found: bool
    path_cost: Optional[int]
    expanded_nodes: int
    peak_frontier: int
    stale_skipped: int
    compute_ms: float
    path: tuple[Pos, ...]


def manhattan(a: Pos, b: Pos) -> int:
    return abs(a[0] - b[0]) + abs(a[1] - b[1])


def _validate_inputs(
    grid: Sequence[Sequence[int]],
    start: Pos,
    goal: Pos,
    algorithm: str,
) -> tuple[int, int]:
    if not grid or not grid[0]:
        raise ValueError("grid must be non-empty")
    rows = len(grid)
    cols = len(grid[0])
    if any(len(row) != cols for row in grid):
        raise ValueError("jagged grid rows are not allowed")
    if not (0 <= start[0] < rows and 0 <= start[1] < cols):
        raise IndexError("start position out of range")
    if not (0 <= goal[0] < rows and 0 <= goal[1] < cols):
        raise IndexError("goal position out of range")
    if algorithm not in ("astar", "dijkstra"):
        raise ValueError(f"unsupported algorithm: {algorithm!r}")
    return rows, cols


class GridStepSolver:
    """Generator-based 4-directional grid pathfinder supporting A* and Dijkstra."""

    def __init__(
        self,
        grid: Sequence[Sequence[int]],
        start: Pos,
        goal: Pos,
        algorithm: str = "astar",
    ) -> None:
        self.rows, self.cols = _validate_inputs(grid, start, goal, algorithm)
        self.grid: list[list[int]] = [list(row) for row in grid]
        self.start = start
        self.goal = goal
        self.algorithm = algorithm
        self.display_name = "A* (Manhattan)" if algorithm == "astar" else "Dijkstra (h = 0)"

        # Per-cell live inspection tables for mouse hover readout.
        self.g_score: dict[Pos, int] = {}
        self.h_score: dict[Pos, int] = {}
        self.parent: dict[Pos, Optional[Pos]] = {}
        self.state: dict[Pos, str] = {}  # "open" | "expanded" | "path"

    def _heuristic(self, pos: Pos) -> int:
        return manhattan(pos, self.goal) if self.algorithm == "astar" else 0

    def _reconstruct_path(self) -> tuple[Pos, ...]:
        path: list[Pos] = []
        cur: Optional[Pos] = self.goal
        while cur is not None:
            path.append(cur)
            if cur == self.start:
                break
            cur = self.parent.get(cur)
        path.reverse()
        for cell in path:
            self.state[cell] = "path"
        return tuple(path)

    def steps(self) -> Generator[StepEvent, None, SolverSummary]:
        """Yield one StepEvent per node expansion, terminating with 'found' or 'no_path'."""
        sr, sc = self.start
        gr, gc = self.goal
        if self.grid[sr][sc] != 0 or self.grid[gr][gc] != 0:
            yield StepEvent(
                kind="no_path",
                step_index=0,
                cell=None,
                g=0,
                h=0,
                f=0,
                pushed=(),
                expanded_count=0,
                frontier_size=0,
                peak_frontier=0,
                stale_skipped=0,
                message="Start or goal cell is blocked by a wall.",
            )
            return SolverSummary(self.display_name, False, None, 0, 0, 0, 0.0, ())

        h0 = self._heuristic(self.start)
        self.g_score[self.start] = 0
        self.h_score[self.start] = h0
        self.parent[self.start] = None
        self.state[self.start] = "open"

        # Min-heap tuples:
        #   A*:       (f = g + h, h, g, r, c) -> smaller h breaks f-ties toward goal
        #   Dijkstra: (g, 0, g, r, c)
        open_heap: list[tuple[int, int, int, int, int]] = [(h0, h0, 0, sr, sc)]
        open_set: set[Pos] = {self.start}

        expanded = 0
        stale_skipped = 0
        peak_frontier = 1

        while open_heap:
            f_val, h_val, g_val, r, c = heapq.heappop(open_heap)
            pos = (r, c)

            # Lazy deletion: skip stale entries BEFORE counting or emitting an expansion.
            if g_val > self.g_score.get(pos, math.inf) or self.state.get(pos) == "expanded":
                stale_skipped += 1
                continue

            open_set.discard(pos)
            self.state[pos] = "expanded"
            expanded += 1

            if pos == self.goal:
                path = self._reconstruct_path()
                yield StepEvent(
                    kind="found",
                    step_index=expanded,
                    cell=pos,
                    g=g_val,
                    h=0,
                    f=g_val,
                    pushed=(),
                    expanded_count=expanded,
                    frontier_size=len(open_set),
                    peak_frontier=peak_frontier,
                    stale_skipped=stale_skipped,
                    path=path,
                    message=f"Goal {pos} reached! Optimal cost = {g_val} ({expanded} nodes expanded).",
                )
                return SolverSummary(
                    algorithm=self.display_name,
                    found=True,
                    path_cost=g_val,
                    expanded_nodes=expanded,
                    peak_frontier=peak_frontier,
                    stale_skipped=stale_skipped,
                    compute_ms=0.0,
                    path=path,
                )

            newly_pushed: list[tuple[int, int, int, int]] = []
            for dr, dc in DIRS:
                nr, nc = r + dr, c + dc
                if 0 <= nr < self.rows and 0 <= nc < self.cols and self.grid[nr][nc] == 0:
                    nxt = (nr, nc)
                    new_g = g_val + 1
                    if new_g < self.g_score.get(nxt, math.inf):
                        nh = self._heuristic(nxt)
                        nf = new_g + nh
                        self.g_score[nxt] = new_g
                        self.h_score[nxt] = nh
                        self.parent[nxt] = pos
                        self.state[nxt] = "open"
                        heapq.heappush(open_heap, (nf, nh, new_g, nr, nc))
                        open_set.add(nxt)
                        newly_pushed.append((nr, nc, new_g, nh))

            if len(open_set) > peak_frontier:
                peak_frontier = len(open_set)

            score_txt = f"g={g_val}, h={h_val}, f={f_val}" if self.algorithm == "astar" else f"g={g_val}"
            pushed_txt = f"pushed {len(newly_pushed)} neighbor(s)" if newly_pushed else "dead end"
            yield StepEvent(
                kind="expand",
                step_index=expanded,
                cell=pos,
                g=g_val,
                h=h_val,
                f=f_val,
                pushed=tuple(newly_pushed),
                expanded_count=expanded,
                frontier_size=len(open_set),
                peak_frontier=peak_frontier,
                stale_skipped=stale_skipped,
                message=f"Pop {pos} ({score_txt}) -> {pushed_txt}.",
            )

        yield StepEvent(
            kind="no_path",
            step_index=expanded,
            cell=None,
            g=0,
            h=0,
            f=0,
            pushed=(),
            expanded_count=expanded,
            frontier_size=0,
            peak_frontier=peak_frontier,
            stale_skipped=stale_skipped,
            message=f"No path exists from {self.start} to {self.goal} ({expanded} reachable cells searched).",
        )
        return SolverSummary(
            algorithm=self.display_name,
            found=False,
            path_cost=None,
            expanded_nodes=expanded,
            peak_frontier=peak_frontier,
            stale_skipped=stale_skipped,
            compute_ms=0.0,
            path=(),
        )


def benchmark_solver(
    grid: Sequence[Sequence[int]],
    start: Pos,
    goal: Pos,
    algorithm: str,
) -> SolverSummary:
    """Run the pure pathfinding loop without StepEvent/string formatting overhead to time CPU cost."""
    rows, cols = _validate_inputs(grid, start, goal, algorithm)
    display_name = "A* (Manhattan)" if algorithm == "astar" else "Dijkstra (h = 0)"
    use_h = algorithm == "astar"
    sr, sc = start
    gr, gc = goal

    t0 = time.perf_counter()
    if grid[sr][sc] != 0 or grid[gr][gc] != 0:
        elapsed_ms = (time.perf_counter() - t0) * 1000.0
        return SolverSummary(display_name, False, None, 0, 0, 0, elapsed_ms, ())

    g_score: dict[Pos, int] = {start: 0}
    parent: dict[Pos, Optional[Pos]] = {start: None}
    closed: set[Pos] = set()
    h0 = abs(sr - gr) + abs(sc - gc) if use_h else 0
    open_heap: list[tuple[int, int, int, int, int]] = [(h0, h0, 0, sr, sc)]
    open_set: set[Pos] = {start}

    expanded = 0
    stale_skipped = 0
    peak_frontier = 1

    while open_heap:
        _, _, g_val, r, c = heapq.heappop(open_heap)
        pos = (r, c)
        if g_val > g_score.get(pos, math.inf) or pos in closed:
            stale_skipped += 1
            continue

        open_set.discard(pos)
        closed.add(pos)
        expanded += 1

        if pos == goal:
            path_list: list[Pos] = []
            cur: Optional[Pos] = goal
            while cur is not None:
                path_list.append(cur)
                if cur == start:
                    break
                cur = parent.get(cur)
            path_list.reverse()
            elapsed_ms = (time.perf_counter() - t0) * 1000.0
            return SolverSummary(
                algorithm=display_name,
                found=True,
                path_cost=g_val,
                expanded_nodes=expanded,
                peak_frontier=peak_frontier,
                stale_skipped=stale_skipped,
                compute_ms=elapsed_ms,
                path=tuple(path_list),
            )

        for dr, dc in DIRS:
            nr, nc = r + dr, c + dc
            if 0 <= nr < rows and 0 <= nc < cols and grid[nr][nc] == 0:
                nxt = (nr, nc)
                new_g = g_val + 1
                if new_g < g_score.get(nxt, math.inf):
                    nh = abs(nr - gr) + abs(nc - gc) if use_h else 0
                    g_score[nxt] = new_g
                    parent[nxt] = pos
                    heapq.heappush(open_heap, (new_g + nh, nh, new_g, nr, nc))
                    open_set.add(nxt)

        if len(open_set) > peak_frontier:
            peak_frontier = len(open_set)

    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    return SolverSummary(
        algorithm=display_name,
        found=False,
        path_cost=None,
        expanded_nodes=expanded,
        peak_frontier=peak_frontier,
        stale_skipped=stale_skipped,
        compute_ms=elapsed_ms,
        path=(),
    )

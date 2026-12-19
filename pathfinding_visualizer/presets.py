"""Built-in starter grids and solvable random maze generator for the pathfinding visualizer."""

from __future__ import annotations

import random
from dataclasses import dataclass

from solvers import Pos, benchmark_solver

DEFAULT_ROWS = 18
DEFAULT_COLS = 28


@dataclass(frozen=True)
class GridPreset:
    name: str
    description: str
    rows: int
    cols: int
    start: Pos
    goal: Pos
    walls: tuple[Pos, ...]

    def to_grid(self) -> list[list[int]]:
        if self.rows <= 0 or self.cols <= 0:
            raise ValueError("preset dimensions must be positive")
        if not (0 <= self.start[0] < self.rows and 0 <= self.start[1] < self.cols):
            raise IndexError("preset start position out of range")
        if not (0 <= self.goal[0] < self.rows and 0 <= self.goal[1] < self.cols):
            raise IndexError("preset goal position out of range")

        grid = [[0] * self.cols for _ in range(self.rows)]
        for r, c in self.walls:
            if 0 <= r < self.rows and 0 <= c < self.cols:
                grid[r][c] = 1
        grid[self.start[0]][self.start[1]] = 0
        grid[self.goal[0]][self.goal[1]] = 0
        return grid


def preset_classic_wall_gap() -> GridPreset:
    """Vertical barrier with a lower passage + side walls highlighting A* vs Dijkstra."""
    walls: set[Pos] = set()
    # Main vertical wall at col 13 spanning full height with a lower gap at rows 13..14
    for r in range(DEFAULT_ROWS):
        if r not in (13, 14):
            walls.add((r, 13))
    # Secondary wing walls for visual interest
    for c in range(5, 13):
        walls.add((6, c))
    for r in range(4, 11):
        walls.add((r, 20))
    for c in range(17, 24):
        walls.add((11, c))
    return GridPreset(
        name="Classic Wall Gap",
        description="Vertical barrier with a lower gap — A* steers to the opening while Dijkstra floods left.",
        rows=DEFAULT_ROWS,
        cols=DEFAULT_COLS,
        start=(3, 3),
        goal=(3, 24),
        walls=tuple(sorted(walls)),
    )


def preset_u_trap() -> GridPreset:
    """Concave U-shaped obstacle directly between Start and Goal."""
    walls: set[Pos] = set()
    for r in range(4, 14):
        walls.add((r, 16))
    for c in range(9, 17):
        walls.add((4, c))
        walls.add((13, c))
    for r in range(0, 4):
        walls.add((r, 21))
    for r in range(12, 18):
        walls.add((r, 22))
    return GridPreset(
        name="U-Trap Detour",
        description="Concave U-cup blocking the direct line — A* probes the cup then escapes around the rim.",
        rows=DEFAULT_ROWS,
        cols=DEFAULT_COLS,
        start=(8, 4),
        goal=(8, 24),
        walls=tuple(sorted(walls)),
    )


def preset_multi_room() -> GridPreset:
    """Three connected chambers with staggered doorways."""
    walls: set[Pos] = set()
    for r in range(DEFAULT_ROWS):
        if r not in (14, 15):
            walls.add((r, 9))
        if r not in (2, 3):
            walls.add((r, 18))
    for c in range(3, 9):
        walls.add((7, c))
    for c in range(10, 16):
        walls.add((10, c))
    for c in range(21, 27):
        walls.add((9, c))
    return GridPreset(
        name="Multi-Room Chicane",
        description="Three chambers with alternating doors for winding robot navigation.",
        rows=DEFAULT_ROWS,
        cols=DEFAULT_COLS,
        start=(2, 2),
        goal=(15, 25),
        walls=tuple(sorted(walls)),
    )


def preset_open_field() -> GridPreset:
    """Empty grid for the purest textbook contrast between A* and Dijkstra."""
    return GridPreset(
        name="Open Field",
        description="Zero walls — A* heads straight to Goal while Dijkstra expands a giant uniform diamond.",
        rows=DEFAULT_ROWS,
        cols=DEFAULT_COLS,
        start=(9, 4),
        goal=(9, 23),
        walls=(),
    )


def generate_random_preset(seed: int | None = None, density: float = 0.27) -> GridPreset:
    """Generate a guaranteed-solvable random obstacle field."""
    if not (0.0 <= density <= 0.65):
        raise ValueError("density must be in [0.0, 0.65]")

    rng = random.Random(seed)
    start: Pos = (2, 2)
    goal: Pos = (DEFAULT_ROWS - 3, DEFAULT_COLS - 3)

    for _ in range(40):
        walls: list[Pos] = []
        grid = [[0] * DEFAULT_COLS for _ in range(DEFAULT_ROWS)]
        for r in range(DEFAULT_ROWS):
            for c in range(DEFAULT_COLS):
                if (r, c) in (start, goal):
                    continue
                if abs(r - start[0]) + abs(c - start[1]) <= 1 or abs(r - goal[0]) + abs(c - goal[1]) <= 1:
                    continue
                if rng.random() < density:
                    grid[r][c] = 1
                    walls.append((r, c))
        if benchmark_solver(grid, start, goal, "astar").found:
            return GridPreset(
                name="Random Obstacles",
                description="Procedurally generated solvable obstacle field.",
                rows=DEFAULT_ROWS,
                cols=DEFAULT_COLS,
                start=start,
                goal=goal,
                walls=tuple(walls),
            )

    return preset_classic_wall_gap()


PRESET_BUILDERS = {
    "Classic Wall Gap": preset_classic_wall_gap,
    "U-Trap Detour": preset_u_trap,
    "Multi-Room Chicane": preset_multi_room,
    "Open Field": preset_open_field,
}

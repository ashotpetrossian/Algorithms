"""Unit tests for the interactive pathfinding visualizer's step-by-step solvers and presets."""

from __future__ import annotations

import pathlib
import sys
import unittest

_THIS_DIR = pathlib.Path(__file__).resolve().parent
_REPO_ROOT = _THIS_DIR.parent
if str(_THIS_DIR) not in sys.path:
    sys.path.insert(0, str(_THIS_DIR))
if str(_REPO_ROOT / "algorithms" / "graphs" / "shortest_paths" / "astar") not in sys.path:
    sys.path.insert(0, str(_REPO_ROOT / "algorithms" / "graphs" / "shortest_paths" / "astar"))

from astar import astar_grid  # type: ignore[import-not-found]
from presets import PRESET_BUILDERS, GridPreset, generate_random_preset
from solvers import GridStepSolver, benchmark_solver


class TestPathfindingVisualizerSolvers(unittest.TestCase):
    def _assert_valid_path(
        self,
        grid: list[list[int]],
        path: tuple[tuple[int, int], ...],
        start: tuple[int, int],
        goal: tuple[int, int],
    ) -> None:
        self.assertGreaterEqual(len(path), 1)
        self.assertEqual(path[0], start)
        self.assertEqual(path[-1], goal)
        for r, c in path:
            self.assertEqual(grid[r][c], 0)
        for (r1, c1), (r2, c2) in zip(path, path[1:]):
            self.assertEqual(abs(r1 - r2) + abs(c1 - c2), 1)

    def test_all_presets_match_optimal_cost_across_astar_dijkstra_and_library(self) -> None:
        for name, builder in PRESET_BUILDERS.items():
            preset = builder()
            grid = preset.to_grid()

            res_a = benchmark_solver(grid, preset.start, preset.goal, "astar")
            res_d = benchmark_solver(grid, preset.start, preset.goal, "dijkstra")
            lib_a = astar_grid(grid, preset.start, preset.goal)

            self.assertTrue(res_a.found, f"A* failed on {name}")
            self.assertTrue(res_d.found, f"Dijkstra failed on {name}")
            self.assertIsNotNone(lib_a)
            assert lib_a is not None

            self.assertEqual(res_a.path_cost, res_d.path_cost, f"Cost mismatch on {name}")
            self.assertEqual(res_a.path_cost, lib_a.cost, f"Library parity mismatch on {name}")
            self.assertEqual(len(res_a.path) - 1, res_a.path_cost)
            self.assertEqual(len(res_d.path) - 1, res_d.path_cost)
            self._assert_valid_path(grid, res_a.path, preset.start, preset.goal)
            self._assert_valid_path(grid, res_d.path, preset.start, preset.goal)
            self.assertLessEqual(res_a.expanded_nodes, res_d.expanded_nodes)

            # Generator steps() must agree with pure-CPU benchmark_solver() on all counts and path.
            for algo, bench in (("astar", res_a), ("dijkstra", res_d)):
                solver = GridStepSolver(grid, preset.start, preset.goal, algorithm=algo)
                gen = solver.steps()
                events = []
                summary = None
                try:
                    while True:
                        events.append(next(gen))
                except StopIteration as stop:
                    summary = stop.value
                self.assertIsNotNone(summary)
                assert summary is not None
                self.assertEqual(events[-1].kind, "found")
                self.assertEqual(summary.path_cost, bench.path_cost)
                self.assertEqual(summary.expanded_nodes, bench.expanded_nodes)
                self.assertEqual(summary.peak_frontier, bench.peak_frontier)
                self.assertEqual(summary.stale_skipped, bench.stale_skipped)
                self.assertEqual(summary.path, bench.path)

    def test_astar_strictly_beats_dijkstra_on_open_field_and_classic_wall(self) -> None:
        for name in ("Open Field", "Classic Wall Gap"):
            preset = PRESET_BUILDERS[name]()
            grid = preset.to_grid()
            res_a = benchmark_solver(grid, preset.start, preset.goal, "astar")
            res_d = benchmark_solver(grid, preset.start, preset.goal, "dijkstra")
            self.assertLess(res_a.expanded_nodes, res_d.expanded_nodes)

    def test_never_emits_duplicate_or_stale_expansions(self) -> None:
        preset = PRESET_BUILDERS["U-Trap Detour"]()
        grid = preset.to_grid()
        for algo in ("astar", "dijkstra"):
            solver = GridStepSolver(grid, preset.start, preset.goal, algorithm=algo)
            seen: set[tuple[int, int]] = set()
            for evt in solver.steps():
                if evt.kind in ("expand", "found") and evt.cell is not None:
                    self.assertNotIn(evt.cell, seen, f"{algo} expanded duplicate cell {evt.cell}")
                    seen.add(evt.cell)

    def test_start_equals_goal_and_blocked_endpoints(self) -> None:
        grid = [[0, 1], [0, 0]]
        for algo in ("astar", "dijkstra"):
            same_open = benchmark_solver(grid, (0, 0), (0, 0), algo)
            self.assertTrue(same_open.found)
            self.assertEqual(same_open.path_cost, 0)
            self.assertEqual(same_open.path, ((0, 0),))
            self.assertEqual(same_open.expanded_nodes, 1)

            same_blocked = benchmark_solver(grid, (0, 1), (0, 1), algo)
            self.assertFalse(same_blocked.found)
            self.assertIsNone(same_blocked.path_cost)
            self.assertEqual(same_blocked.expanded_nodes, 0)

            blocked_goal = benchmark_solver(grid, (0, 0), (0, 1), algo)
            self.assertFalse(blocked_goal.found)
            self.assertEqual(blocked_goal.expanded_nodes, 0)

    def test_unreachable_and_input_validation_and_immutability(self) -> None:
        walled = [[0, 1, 0], [0, 1, 0], [0, 1, 0]]
        snapshot = [row[:] for row in walled]
        for algo in ("astar", "dijkstra"):
            res = benchmark_solver(walled, (0, 0), (2, 2), algo)
            self.assertFalse(res.found)
            self.assertIsNone(res.path_cost)
            self.assertEqual(res.path, ())
            self.assertEqual(res.expanded_nodes, 3)

            solver = GridStepSolver(walled, (0, 0), (2, 2), algorithm=algo)
            list(solver.steps())
            self.assertEqual(walled, snapshot)

        with self.assertRaises(ValueError):
            GridStepSolver([], (0, 0), (0, 0))
        with self.assertRaises(ValueError):
            GridStepSolver([[0, 0], [0]], (0, 0), (0, 1))
        with self.assertRaises(ValueError):
            GridStepSolver([[0]], (0, 0), (0, 0), algorithm="bfs")
        with self.assertRaises(IndexError):
            GridStepSolver([[0]], (1, 0), (0, 0))
        with self.assertRaises(IndexError):
            GridStepSolver([[0]], (0, 0), (0, 1))

    def test_random_maze_determinism_and_preset_validation(self) -> None:
        p1 = generate_random_preset(seed=42)
        p2 = generate_random_preset(seed=42)
        self.assertEqual(p1, p2)

        grid = p1.to_grid()
        res_a = benchmark_solver(grid, p1.start, p1.goal, "astar")
        res_d = benchmark_solver(grid, p1.start, p1.goal, "dijkstra")
        self.assertTrue(res_a.found)
        self.assertTrue(res_d.found)
        self.assertEqual(res_a.path_cost, res_d.path_cost)

        with self.assertRaises(ValueError):
            generate_random_preset(seed=1, density=0.9)
        with self.assertRaises(IndexError):
            GridPreset("bad", "bad", 2, 2, (5, 0), (0, 0), ()).to_grid()


if __name__ == "__main__":
    unittest.main()

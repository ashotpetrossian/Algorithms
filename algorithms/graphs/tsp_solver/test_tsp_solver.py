"""Unit tests for tsp_solver."""

from itertools import permutations
from typing import Optional
import unittest

from tsp_solver import TspResult, solve_tsp


def verify_valid_tour(
    n: int,
    edges: list[tuple[int, int, int]],
    start: int,
    undirected: bool,
    res: TspResult,
) -> None:
    assert len(res.tour) == n + 1
    assert res.tour[0] == start and res.tour[-1] == start
    assert sorted(res.tour[:-1]) == list(range(n))
    if n <= 1:
        assert res.min_cost == 0
        return

    total = 0
    for i in range(n):
        u, v = res.tour[i], res.tour[i + 1]
        candidates = [
            w for a, b, w in edges if (a == u and b == v) or (undirected and a == v and b == u)
        ]
        assert candidates, f"missing edge {u}->{v}"
        total += min(candidates)
    assert res.min_cost == total


def brute_force_tsp(
    n: int,
    edges: list[tuple[int, int, int]],
    start: int,
    undirected: bool,
) -> Optional[int]:
    if n == 0:
        return None
    if n == 1:
        return 0
    cost: list[list[Optional[int]]] = [[None] * n for _ in range(n)]
    for u, v, w in edges:
        if u == v:
            continue
        if cost[u][v] is None or w < cost[u][v]:  # type: ignore[operator]
            cost[u][v] = w
        if undirected and (cost[v][u] is None or w < cost[v][u]):  # type: ignore[operator]
            cost[v][u] = w

    best: Optional[int] = None
    others = [i for i in range(n) if i != start]
    for perm in permutations(others):
        path = [start, *perm, start]
        total = 0
        ok = True
        for a, b in zip(path, path[1:]):
            w = cost[a][b]
            if w is None:
                ok = False
                break
            total += w
        if ok and (best is None or total < best):
            best = total
    return best


class TestTspSolver(unittest.TestCase):
    def test_classic_four_city_tour(self) -> None:
        edges = [(0, 1, 10), (0, 2, 15), (0, 3, 20), (1, 2, 35), (1, 3, 25), (2, 3, 30)]
        res = solve_tsp(4, edges, start=0, undirected=True)
        self.assertIsNotNone(res)
        assert res is not None
        self.assertEqual(res.min_cost, 80)
        verify_valid_tour(4, edges, 0, True, res)
        self.assertIn(res.tour, ([0, 1, 3, 2, 0], [0, 2, 3, 1, 0]))

    def test_single_node_parallel_edges_self_loops_and_bounds(self) -> None:
        one = solve_tsp(1, [], start=0)
        self.assertEqual(one, TspResult(0, [0, 0]))

        one_loop = solve_tsp(1, [(0, 0, -42)], start=0)
        self.assertEqual(one_loop, TspResult(0, [0, 0]))
        with self.assertRaises(IndexError):
            solve_tsp(1, [(0, 1, 5)], start=0)

        # Parallel edges (both orders) and self-loops ignored
        edges1 = [(0, 0, -100), (0, 1, 50), (0, 1, 5), (1, 2, 6), (2, 0, 7)]
        edges2 = [(0, 1, 5), (0, 1, 50), (1, 2, 6), (2, 0, 7)]
        self.assertEqual(solve_tsp(3, edges1, start=0, undirected=True).min_cost, 18)  # type: ignore[union-attr]
        self.assertEqual(solve_tsp(3, edges2, start=0, undirected=True).min_cost, 18)  # type: ignore[union-attr]

        # Empty / invalid dimensions / out-of-range indices
        self.assertIsNone(solve_tsp(0, []))
        self.assertIsNone(solve_tsp(0, (e for e in [])))
        with self.assertRaises(IndexError):
            solve_tsp(0, [(0, 0, 1)])
        with self.assertRaises(IndexError):
            solve_tsp(0, (e for e in [(0, 0, 1)]))
        with self.assertRaises(ValueError):
            solve_tsp(-1, [])
        with self.assertRaises(ValueError):
            solve_tsp(21, [])
        with self.assertRaises(IndexError):
            solve_tsp(3, [], start=3)
        with self.assertRaises(IndexError):
            solve_tsp(3, [], start=-1)
        with self.assertRaises(IndexError):
            solve_tsp(3, [(-1, 2, 1)])
        with self.assertRaises(IndexError):
            solve_tsp(3, [(0, 3, 1)])

    def test_directed_asymmetric_and_unreachable(self) -> None:
        dir_res = solve_tsp(3, [(0, 1, 2), (1, 2, 3), (2, 0, 4), (0, 2, 100)], start=0, undirected=False)
        self.assertEqual(dir_res, TspResult(9, [0, 1, 2, 0]))

        self.assertIsNone(solve_tsp(2, [(0, 1, 5)], start=0, undirected=False))
        self.assertIsNone(solve_tsp(4, [(0, 1, -5), (1, 2, -5)], start=0, undirected=True))

    def test_large_weights_negative_tours_and_nonzero_start(self) -> None:
        huge = 10**22 + 7  # exceeds 64-bit float precision if floats were used
        edges = [(0, 1, huge), (1, 2, huge + 1), (2, 0, huge + 2)]
        res = solve_tsp(3, edges, start=1, undirected=True)
        self.assertIsNotNone(res)
        assert res is not None
        self.assertEqual(res.min_cost, 3 * huge + 3)
        verify_valid_tour(3, edges, 1, True, res)

        neg_edges = [(0, 1, -10), (1, 2, -20), (2, 0, 5)]
        neg_res = solve_tsp(3, neg_edges, start=2, undirected=False)
        self.assertEqual(neg_res, TspResult(-25, [2, 0, 1, 2]))

    def test_matches_brute_force(self) -> None:
        graph5 = [
            (0, 1, 7), (1, 0, 12), (0, 2, 3), (2, 0, 9),
            (0, 3, -4), (3, 4, 8), (4, 0, 6), (1, 2, 5),
            (2, 3, 2), (3, 1, 4), (1, 4, 15), (4, 2, -1),
            (2, 4, 11), (4, 1, 3), (3, 0, 10),
        ]
        for undirected in (True, False):
            for start in range(5):
                expected = brute_force_tsp(5, graph5, start, undirected)
                actual = solve_tsp(5, graph5, start=start, undirected=undirected)
                if expected is None:
                    self.assertIsNone(actual)
                else:
                    self.assertIsNotNone(actual)
                    assert actual is not None
                    self.assertEqual(actual.min_cost, expected)
                    verify_valid_tour(5, graph5, start, undirected, actual)


if __name__ == "__main__":
    unittest.main()

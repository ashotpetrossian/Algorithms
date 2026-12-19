import unittest
from astar import astar_grid, astar_search


class TestAStar(unittest.TestCase):
    def test_grid_around_obstacle(self) -> None:
        grid = [
            [0, 0, 1, 0, 0],
            [0, 0, 1, 0, 0],
            [0, 0, 1, 0, 0],
            [0, 0, 0, 0, 0],
            [0, 0, 1, 0, 0],
        ]
        res = astar_grid(grid, (0, 0), (0, 4))
        self.assertIsNotNone(res)
        assert res is not None
        self.assertEqual(res.cost, 10)
        self.assertGreater(res.expanded_nodes, 0)
        self.assertEqual(res.path[0], (0, 0))
        self.assertEqual(res.path[-1], (0, 4))
        self.assertEqual(len(res.path), 11)
        self.assertTrue(all(grid[r][c] == 0 for r, c in res.path))
        for (r0, c0), (r1, c1) in zip(res.path, res.path[1:]):
            self.assertEqual(abs(r1 - r0) + abs(c1 - c0), 1)

    def test_grid_unreachable_and_blocked(self) -> None:
        walled = [[0, 1, 0], [0, 1, 0], [0, 1, 0]]
        self.assertIsNone(astar_grid(walled, (0, 0), (2, 2)))
        self.assertIsNone(astar_grid(walled, (0, 1), (2, 2)))
        self.assertIsNone(astar_grid(walled, (0, 0), (1, 1)))

        trivial = astar_grid(walled, (0, 0), (0, 0))
        self.assertIsNotNone(trivial)
        assert trivial is not None
        self.assertEqual(trivial.cost, 0)
        self.assertEqual(trivial.expanded_nodes, 1)
        self.assertEqual(trivial.path, [(0, 0)])

        one_open = astar_grid([[0]], (0, 0), (0, 0))
        assert one_open is not None
        self.assertEqual(one_open.cost, 0)
        self.assertEqual(one_open.path, [(0, 0)])
        self.assertIsNone(astar_grid([[1]], (0, 0), (0, 0)))

    def test_inconsistent_admissible_reopening(self) -> None:
        edges = [(0, 1, 3), (0, 2, 1), (2, 1, 1), (1, 3, 10)]
        h = [0, 0, 10, 0]
        res = astar_search(4, edges, 0, 3, lambda v: h[v], directed=True)
        self.assertIsNotNone(res)
        assert res is not None
        self.assertEqual(res.cost, 12)
        self.assertEqual(res.path, [0, 2, 1, 3])

    def test_graph_zero_weights_cycles_and_directedness(self) -> None:
        zero_cycle_edges = [(0, 1, 0), (1, 0, 0), (1, 2, 3), (0, 2, 5)]
        zres = astar_search(3, zero_cycle_edges, 0, 2, lambda _: 0, directed=True)
        assert zres is not None
        self.assertEqual(zres.cost, 3)
        self.assertEqual(zres.path, [0, 1, 2])

        self_res = astar_search(3, zero_cycle_edges, 1, 1, lambda _: 0, directed=True)
        assert self_res is not None
        self.assertEqual(self_res.cost, 0)
        self.assertEqual(self_res.expanded_nodes, 1)
        self.assertEqual(self_res.path, [1])

        one_way = [(1, 0, 2), (0, 0, 4)]
        self.assertIsNone(astar_search(2, one_way, 0, 1, lambda _: 0, directed=True))

        undir_res = astar_search(2, one_way, 0, 1, lambda _: 0, directed=False)
        assert undir_res is not None
        self.assertEqual(undir_res.cost, 2)
        self.assertEqual(undir_res.path, [0, 1])

    def test_heuristic_prunes_vs_dijkstra(self) -> None:
        n = 10
        edges: list[tuple[int, int, int]] = []
        for r in range(n):
            for c in range(n):
                u = r * n + c
                if r + 1 < n:
                    edges.append((u, (r + 1) * n + c, 1))
                if c + 1 < n:
                    edges.append((u, r * n + (c + 1), 1))
        zero_res = astar_search(n * n, edges, 0, n * n - 1, lambda _: 0, directed=False)
        manh_res = astar_search(
            n * n, edges, 0, n * n - 1,
            lambda u: ((n - 1) - (u // n)) + ((n - 1) - (u % n)),
            directed=False,
        )
        assert zero_res is not None and manh_res is not None
        self.assertEqual(manh_res.cost, zero_res.cost)
        self.assertLess(manh_res.expanded_nodes, zero_res.expanded_nodes)

    def test_validation_errors(self) -> None:
        with self.assertRaises(ValueError):
            astar_grid([], (0, 0), (0, 0))
        with self.assertRaises(ValueError):
            astar_grid([[]], (0, 0), (0, 0))
        with self.assertRaises(ValueError):
            astar_grid([[0, 0], [0]], (0, 0), (0, 1))
        with self.assertRaises(IndexError):
            astar_grid([[0, 0]], (0, 0), (0, 2))
        with self.assertRaises(IndexError):
            astar_grid([[0, 0]], (-1, 0), (0, 1))
        with self.assertRaises(ValueError):
            astar_search(-1, [], 0, 0, lambda _: 0)
        with self.assertRaises(IndexError):
            astar_search(0, [], 0, 0, lambda _: 0)
        with self.assertRaises(IndexError):
            astar_search(2, [(0, 2, 1)], 0, 1, lambda _: 0)
        with self.assertRaises(ValueError):
            astar_search(2, [(0, 1, -1)], 0, 1, lambda _: 0)
        with self.assertRaises(ValueError):
            astar_search(2, [(0, 1, 1)], 0, 1, lambda _: -1)
        with self.assertRaises(IndexError):
            astar_search(2, [], 0, 2, lambda _: 0)
        with self.assertRaises(IndexError):
            astar_search(2, [], -1, 1, lambda _: 0)


if __name__ == "__main__":
    unittest.main()

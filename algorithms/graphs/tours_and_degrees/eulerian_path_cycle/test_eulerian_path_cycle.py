"""Unit tests for eulerian_path_cycle."""

import unittest
from collections import Counter

from eulerian_path_cycle import find_directed_eulerian_path


class TestEulerianPathCycle(unittest.TestCase):
    def verify_eulerian_trail(
        self, edges: list[tuple[int, int]], path: list[int]
    ) -> None:
        self.assertEqual(len(path), len(edges) + 1)
        used = [(path[i], path[i + 1]) for i in range(len(edges))]
        self.assertEqual(Counter(used), Counter(edges))

    def test_finds_cycle_and_path(self) -> None:
        cycle_edges = [(0, 1), (1, 2), (2, 0), (1, 3), (3, 1)]
        cyc = find_directed_eulerian_path(4, cycle_edges)
        self.assertIsNotNone(cyc)
        assert cyc is not None
        self.assertTrue(cyc.is_cycle)
        self.assertEqual(cyc.vertices[0], cyc.vertices[-1])
        self.verify_eulerian_trail(cycle_edges, cyc.vertices)

        path_edges = [(0, 1), (1, 2), (2, 1), (1, 3)]
        p = find_directed_eulerian_path(4, path_edges)
        self.assertIsNotNone(p)
        assert p is not None
        self.assertFalse(p.is_cycle)
        self.assertEqual(p.vertices[0], 0)
        self.assertEqual(p.vertices[-1], 3)
        self.verify_eulerian_trail(path_edges, p.vertices)

        rev_path = [(2, 1), (1, 0)]
        rp = find_directed_eulerian_path(3, rev_path)
        self.assertIsNotNone(rp)
        assert rp is not None
        self.assertFalse(rp.is_cycle)
        self.assertEqual(rp.vertices, [2, 1, 0])

    def test_nested_detours_self_loops_multi_edges_and_isolated(self) -> None:
        nested = [
            (0, 1), (1, 2), (2, 0), (1, 3), (3, 4),
            (4, 1), (3, 5), (5, 3), (2, 6), (6, 2),
        ]
        nested_res = find_directed_eulerian_path(7, nested)
        self.assertIsNotNone(nested_res)
        assert nested_res is not None
        self.assertTrue(nested_res.is_cycle)
        self.assertEqual(nested_res.vertices[0], nested_res.vertices[-1])
        self.verify_eulerian_trail(nested, nested_res.vertices)

        single_loop = find_directed_eulerian_path(1, [(0, 0)])
        self.assertIsNotNone(single_loop)
        assert single_loop is not None
        self.assertTrue(single_loop.is_cycle)
        self.assertEqual(single_loop.vertices, [0, 0])

        multi = [(1, 1), (1, 2), (2, 1), (1, 2), (2, 3), (3, 1)]
        multi_res = find_directed_eulerian_path(5, multi)
        self.assertIsNotNone(multi_res)
        assert multi_res is not None
        self.assertTrue(multi_res.is_cycle)
        self.assertEqual(multi_res.vertices[0], multi_res.vertices[-1])
        self.verify_eulerian_trail(multi, multi_res.vertices)

    def test_empty_disconnected_invalid_degrees_and_bounds(self) -> None:
        empty_zero = find_directed_eulerian_path(0, [])
        self.assertIsNotNone(empty_zero)
        assert empty_zero is not None
        self.assertTrue(empty_zero.is_cycle)
        self.assertEqual(empty_zero.vertices, [])

        empty_non_zero = find_directed_eulerian_path(4, [])
        self.assertIsNotNone(empty_non_zero)
        assert empty_non_zero is not None
        self.assertTrue(empty_non_zero.is_cycle)
        self.assertEqual(empty_non_zero.vertices, [0])

        self.assertIsNone(find_directed_eulerian_path(4, [(0, 1), (1, 0), (2, 3), (3, 2)]))
        self.assertIsNone(find_directed_eulerian_path(4, [(0, 1), (2, 3), (3, 2)]))
        self.assertIsNone(find_directed_eulerian_path(2, [(0, 0), (1, 1)]))

        self.assertIsNone(find_directed_eulerian_path(3, [(0, 1), (0, 2)]))
        self.assertIsNone(find_directed_eulerian_path(3, [(1, 0), (2, 0)]))
        self.assertIsNone(find_directed_eulerian_path(4, [(0, 1), (2, 3)]))

        with self.assertRaises(ValueError):
            find_directed_eulerian_path(-1, [])
        for bad_edges in ([(0, 2)], [(2, 0)], [(-1, 0)], [(0, -1)]):
            with self.assertRaises(IndexError):
                find_directed_eulerian_path(2, bad_edges)
        with self.assertRaises(IndexError):
            find_directed_eulerian_path(0, [(0, 0)])

    def test_iterative_stack_deep_edge_chain(self) -> None:
        n = 10000
        chain = [(i, i + 1) for i in range(n)]
        path_res = find_directed_eulerian_path(n + 1, chain)
        self.assertIsNotNone(path_res)
        assert path_res is not None
        self.assertFalse(path_res.is_cycle)
        self.assertEqual(path_res.vertices[0], 0)
        self.assertEqual(path_res.vertices[-1], n)
        self.assertEqual(len(path_res.vertices), n + 1)

        chain.append((n, 0))
        cyc_res = find_directed_eulerian_path(n + 1, chain)
        self.assertIsNotNone(cyc_res)
        assert cyc_res is not None
        self.assertTrue(cyc_res.is_cycle)
        self.assertEqual(cyc_res.vertices[0], cyc_res.vertices[-1])
        self.assertEqual(len(cyc_res.vertices), n + 2)


if __name__ == "__main__":
    unittest.main()

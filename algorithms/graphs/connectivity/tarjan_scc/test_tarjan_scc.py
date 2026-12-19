"""Unit tests for tarjan_scc."""

import unittest

from tarjan_scc import tarjan_scc


class TestTarjanScc(unittest.TestCase):
    def test_cycles_and_reverse_topological_order(self) -> None:
        edges = [(0, 1), (1, 2), (2, 0), (2, 3), (3, 4), (4, 3), (4, 5)]
        self.assertEqual(tarjan_scc(6, edges), [[5], [3, 4], [0, 1, 2]])

    def test_empty_singleton_self_loops_parallel_and_disconnected(self) -> None:
        self.assertEqual(tarjan_scc(0, []), [])
        self.assertEqual(tarjan_scc(1, []), [[0]])
        self.assertEqual(tarjan_scc(1, [(0, 0)]), [[0]])
        edges = ((0, 0), (0, 1), (0, 1), (1, 0), (1, 1), (3, 4), (4, 3))
        self.assertEqual(sorted(tarjan_scc(5, edges)), [[0, 1], [2], [3, 4]])

    def test_cross_edges_to_popped_sccs_do_not_merge(self) -> None:
        cross_root = tarjan_scc(4, [(0, 1), (1, 0), (2, 3), (3, 2), (2, 1)])
        self.assertEqual(cross_root, [[0, 1], [2, 3]])
        same_tree = tarjan_scc(4, [(0, 1), (0, 2), (2, 1), (2, 3), (3, 2)])
        self.assertEqual(same_tree, [[1], [2, 3], [0]])

    def test_dag_complete_graph_and_deep_iterative_cycle(self) -> None:
        self.assertEqual(tarjan_scc(4, [(0, 1), (1, 2), (2, 3)]), [[3], [2], [1], [0]])
        k5 = [(u, v) for u in range(5) for v in range(5) if u != v]
        self.assertEqual(tarjan_scc(5, k5), [[0, 1, 2, 3, 4]])

        # Deep cycle exceeds Python's default ~1000 recursion limit to verify iterative DFS.
        n = 2500
        deep_edges = ((i, (i + 1) % n) for i in range(n))
        self.assertEqual(tarjan_scc(n, deep_edges), [list(range(n))])

    def test_bounds_errors(self) -> None:
        with self.assertRaises(ValueError):
            tarjan_scc(-1, [])
        for num_v, bad_edges in [
            (3, [(0, 3)]),
            (3, [(3, 0)]),
            (3, [(-1, 0)]),
            (3, [(0, -1)]),
            (0, [(0, 0)]),
        ]:
            with self.subTest(num_v=num_v, bad_edges=bad_edges):
                with self.assertRaises(IndexError):
                    tarjan_scc(num_v, bad_edges)


if __name__ == "__main__":
    unittest.main()

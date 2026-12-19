"""Unit tests for hamiltonian_path_cycle."""

import unittest

from hamiltonian_path_cycle import analyze_hamiltonian


class TestHamiltonianPathCycle(unittest.TestCase):
    def assert_valid_walk(
        self,
        num_vertices: int,
        edges: list[tuple[int, int]],
        walk: list[int],
        is_cycle: bool,
    ) -> None:
        expected_len = num_vertices + 1 if is_cycle else num_vertices
        self.assertEqual(len(walk), expected_len)
        if is_cycle:
            self.assertGreaterEqual(num_vertices, 3)
            self.assertEqual(walk[0], walk[-1])

        self.assertEqual(set(walk[:num_vertices]), set(range(num_vertices)))
        edge_set = {(u, v) for u, v in edges if u != v} | {(v, u) for u, v in edges if u != v}
        for i in range(len(walk) - 1):
            self.assertIn((walk[i], walk[i + 1]), edge_set)

    def test_complete_and_cycle_graphs(self) -> None:
        k5 = [(i, j) for i in range(5) for j in range(i + 1, 5)]
        res = analyze_hamiltonian(5, k5)
        self.assertEqual(res.directed_path_count, 120)
        self.assertTrue(res.has_path)
        self.assertTrue(res.has_cycle)
        self.assert_valid_walk(5, k5, res.sample_path, is_cycle=False)
        self.assert_valid_walk(5, k5, res.sample_cycle, is_cycle=True)

        diamond = [(0, 1), (1, 2), (2, 3), (3, 0), (0, 2)]
        d_res = analyze_hamiltonian(4, diamond)
        self.assertEqual(d_res.directed_path_count, 12)
        self.assertTrue(d_res.has_path)
        self.assertTrue(d_res.has_cycle)
        self.assert_valid_walk(4, diamond, d_res.sample_path, is_cycle=False)
        self.assert_valid_walk(4, diamond, d_res.sample_cycle, is_cycle=True)

        c5 = [(0, 1), (1, 2), (2, 3), (3, 4), (4, 0)]
        c5_res = analyze_hamiltonian(5, c5)
        self.assertEqual(c5_res.directed_path_count, 10)
        self.assertTrue(c5_res.has_path)
        self.assertTrue(c5_res.has_cycle)
        self.assert_valid_walk(5, c5, c5_res.sample_path, is_cycle=False)
        self.assert_valid_walk(5, c5, c5_res.sample_cycle, is_cycle=True)

        k3 = [(0, 1), (1, 2), (2, 0)]
        k3_res = analyze_hamiltonian(3, k3)
        self.assertEqual(k3_res.directed_path_count, 6)
        self.assertTrue(k3_res.has_path)
        self.assertTrue(k3_res.has_cycle)
        self.assert_valid_walk(3, k3, k3_res.sample_path, is_cycle=False)
        self.assert_valid_walk(3, k3, k3_res.sample_cycle, is_cycle=True)

    def test_deduplication_path_star_and_n2_regression(self) -> None:
        k2_edges = [(0, 1), (1, 0), (0, 1), (0, 0), (1, 1)]
        k2 = analyze_hamiltonian(2, k2_edges)
        self.assertTrue(k2.has_path)
        self.assertFalse(k2.has_cycle)
        self.assertEqual(k2.directed_path_count, 2)
        self.assert_valid_walk(2, k2_edges, k2.sample_path, is_cycle=False)
        self.assertEqual(k2.sample_cycle, [])

        p4_edges = [(0, 1), (1, 2), (2, 3)]
        p4 = analyze_hamiltonian(4, p4_edges)
        self.assertTrue(p4.has_path)
        self.assertFalse(p4.has_cycle)
        self.assertEqual(p4.directed_path_count, 2)
        self.assert_valid_walk(4, p4_edges, p4.sample_path, is_cycle=False)
        self.assertEqual(p4.sample_cycle, [])

        star = analyze_hamiltonian(4, [(0, 1), (0, 2), (0, 3)])
        self.assertFalse(star.has_path)
        self.assertFalse(star.has_cycle)
        self.assertEqual(star.directed_path_count, 0)
        self.assertEqual(star.sample_path, [])
        self.assertEqual(star.sample_cycle, [])

    def test_degree_two_non_hamiltonian_and_disconnected_graphs(self) -> None:
        bridged = [(0, 1), (1, 2), (2, 0), (3, 4), (4, 5), (5, 3), (2, 3)]
        b_res = analyze_hamiltonian(6, bridged)
        self.assertEqual(b_res.directed_path_count, 8)
        self.assertTrue(b_res.has_path)
        self.assertFalse(b_res.has_cycle)
        self.assert_valid_walk(6, bridged, b_res.sample_path, is_cycle=False)
        self.assertEqual(b_res.sample_cycle, [])

        petersen = [
            (0, 1), (1, 2), (2, 3), (3, 4), (4, 0),
            (5, 7), (7, 9), (9, 6), (6, 8), (8, 5),
            (0, 5), (1, 6), (2, 7), (3, 8), (4, 9),
        ]
        p_res = analyze_hamiltonian(10, petersen)
        self.assertTrue(p_res.has_path)
        self.assertFalse(p_res.has_cycle)
        self.assert_valid_walk(10, petersen, p_res.sample_path, is_cycle=False)
        self.assertEqual(p_res.sample_cycle, [])

        disjoint = analyze_hamiltonian(6, [(0, 1), (1, 2), (2, 0), (3, 4), (4, 5), (5, 3)])
        self.assertFalse(disjoint.has_path)
        self.assertFalse(disjoint.has_cycle)
        self.assertEqual(disjoint.directed_path_count, 0)

        edgeless = analyze_hamiltonian(3, [])
        self.assertFalse(edgeless.has_path)
        self.assertFalse(edgeless.has_cycle)
        self.assertEqual(edgeless.directed_path_count, 0)

    def test_bounds_and_edge_cases(self) -> None:
        empty = analyze_hamiltonian(0, [])
        self.assertEqual(empty.directed_path_count, 0)
        self.assertFalse(empty.has_path)
        self.assertFalse(empty.has_cycle)
        self.assertEqual(empty.sample_path, [])
        self.assertEqual(empty.sample_cycle, [])
        with self.assertRaises(IndexError):
            analyze_hamiltonian(0, [(0, 0)])

        single = analyze_hamiltonian(1, [])
        self.assertEqual(single.directed_path_count, 1)
        self.assertTrue(single.has_path)
        self.assertFalse(single.has_cycle)
        self.assertEqual(single.sample_path, [0])
        self.assertEqual(single.sample_cycle, [])

        single_loop = analyze_hamiltonian(1, [(0, 0)])
        self.assertEqual(single_loop.directed_path_count, 1)
        self.assertTrue(single_loop.has_path)
        self.assertFalse(single_loop.has_cycle)
        self.assertEqual(single_loop.sample_path, [0])
        with self.assertRaises(IndexError):
            analyze_hamiltonian(1, [(0, 1)])

        with self.assertRaises(ValueError):
            analyze_hamiltonian(-1, [])
        with self.assertRaises(ValueError):
            analyze_hamiltonian(21, [])
        with self.assertRaises(IndexError):
            analyze_hamiltonian(3, [(0, 3)])
        with self.assertRaises(IndexError):
            analyze_hamiltonian(3, [(-1, 2)])


if __name__ == "__main__":
    unittest.main()

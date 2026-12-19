"""Unit tests for floyd_warshall."""

import math
import unittest

from floyd_warshall import FloydWarshall, PathStatus


class TestFloydWarshall(unittest.TestCase):
    def test_shortest_paths_with_negative_edges_and_invariants(self) -> None:
        edges = [(0, 1, 3), (0, 3, 9), (1, 2, 4), (2, 0, 2), (2, 3, 1), (3, 1, -2)]
        fw = FloydWarshall(4, edges)
        self.assertEqual(fw.num_vertices, 4)
        self.assertFalse(fw.has_negative_cycle)

        expected = [
            [0, 3, 7, 8],
            [6, 0, 4, 5],
            [2, -1, 0, 1],
            [4, -2, 2, 0],
        ]
        for i in range(4):
            for j in range(4):
                self.assertEqual(fw.distance(i, j), expected[i][j])
                res = fw.reconstruct_path(i, j)
                self.assertEqual(res.status, PathStatus.FOUND)
                self.assertEqual(res.distance, expected[i][j])
                self.assertEqual(res.vertices[0], i)
                self.assertEqual(res.vertices[-1], j)
                for k in range(4):
                    self.assertLessEqual(fw.distance(i, j), fw.distance(i, k) + fw.distance(k, j))

        self.assertEqual(fw.reconstruct_path(0, 3).vertices, [0, 1, 2, 3])
        self.assertEqual(fw.reconstruct_path(2, 1).vertices, [2, 3, 1])
        self.assertEqual(fw.reconstruct_path(3, 0).vertices, [3, 1, 2, 0])

    def test_negative_cycle_propagation_and_unaffected_pairs(self) -> None:
        neg = FloydWarshall(6, [(0, 1, 4), (1, 2, -2), (2, 1, -1), (2, 3, 5), (4, 5, 7)])
        self.assertTrue(neg.has_negative_cycle)
        self.assertEqual(neg.distance(0, 3), -math.inf)
        self.assertEqual(neg.distance(1, 1), -math.inf)
        self.assertEqual(neg.reconstruct_path(0, 3).status, PathStatus.NEGATIVE_CYCLE)
        self.assertEqual(neg.reconstruct_path(1, 1).status, PathStatus.NEGATIVE_CYCLE)
        self.assertEqual(neg.reconstruct_path(4, 3).status, PathStatus.UNREACHABLE)

        self.assertEqual(neg.reconstruct_path(0, 0).status, PathStatus.FOUND)
        self.assertEqual(neg.reconstruct_path(3, 3).status, PathStatus.FOUND)

        res_45 = neg.reconstruct_path(4, 5)
        self.assertEqual(res_45.status, PathStatus.FOUND)
        self.assertEqual(res_45.distance, 7)
        self.assertEqual(res_45.vertices, [4, 5])

    def test_empty_single_vertex_parallel_edges_and_zero_cycle(self) -> None:
        empty = FloydWarshall(0, [])
        self.assertEqual(empty.num_vertices, 0)
        self.assertFalse(empty.has_negative_cycle)
        with self.assertRaises(IndexError):
            empty.distance(0, 0)
        with self.assertRaises(IndexError):
            empty.reconstruct_path(0, 0)

        single_pos = FloydWarshall(1, [(0, 0, 5)])
        self.assertFalse(single_pos.has_negative_cycle)
        self.assertEqual(single_pos.distance(0, 0), 0)
        self.assertEqual(single_pos.reconstruct_path(0, 0).vertices, [0])

        single_neg = FloydWarshall(1, [(0, 0, -2)])
        self.assertTrue(single_neg.has_negative_cycle)
        self.assertEqual(single_neg.distance(0, 0), -math.inf)
        self.assertEqual(single_neg.reconstruct_path(0, 0).status, PathStatus.NEGATIVE_CYCLE)

        parallel_zero = FloydWarshall(
            3, ((0, 1, 10), (0, 1, 2), (0, 1, 7), (1, 0, -2), (1, 2, 3))
        )
        self.assertFalse(parallel_zero.has_negative_cycle)
        self.assertEqual(parallel_zero.distance(0, 2), 5)
        self.assertEqual(parallel_zero.reconstruct_path(0, 2).vertices, [0, 1, 2])
        self.assertEqual(parallel_zero.reconstruct_path(2, 0).status, PathStatus.UNREACHABLE)

    def test_validation_and_large_integer_weights(self) -> None:
        with self.assertRaises(ValueError):
            FloydWarshall(-1, [])
        with self.assertRaises(IndexError):
            FloydWarshall(2, [(0, 2, 1)])
        with self.assertRaises(IndexError):
            FloydWarshall(2, [(-1, 1, 1)])

        for bad_weight in (math.inf, -math.inf, math.nan):
            with self.assertRaises(ValueError):
                FloydWarshall(2, [(0, 1, bad_weight)])

        fw = FloydWarshall(2, [])
        with self.assertRaises(IndexError):
            fw.distance(0, 2)
        with self.assertRaises(IndexError):
            fw.reconstruct_path(2, 0)

        huge = -(1 << 2000)
        large_neg = FloydWarshall(3, [(0, 1, huge), (1, 2, huge)])
        self.assertFalse(large_neg.has_negative_cycle)
        res = large_neg.reconstruct_path(0, 2)
        self.assertEqual(res.status, PathStatus.FOUND)
        self.assertEqual(res.distance, 2 * huge)
        self.assertEqual(res.vertices, [0, 1, 2])


if __name__ == "__main__":
    unittest.main()

import math
import unittest
from dijkstra import DijkstraResult, dijkstra


class TestDijkstra(unittest.TestCase):
    def test_directed_shortest_paths(self) -> None:
        edges = [
            (0, 1, 10), (0, 2, 3), (1, 2, 1), (1, 3, 2),
            (2, 1, 4), (2, 3, 8), (2, 4, 2), (3, 4, 7), (4, 3, 9),
        ]
        res = dijkstra(5, edges, 0, directed=True)
        self.assertEqual(res.source, 0)
        self.assertEqual(res.distances, [0, 7, 3, 9, 5])
        for v in range(5):
            self.assertTrue(res.is_reachable(v))
        self.assertEqual(res.reconstruct_path(0), [0])
        self.assertEqual(res.reconstruct_path(1), [0, 2, 1])
        self.assertEqual(res.reconstruct_path(2), [0, 2])
        self.assertEqual(res.reconstruct_path(3), [0, 2, 1, 3])
        self.assertEqual(res.reconstruct_path(4), [0, 2, 4])

    def test_undirected_and_unreachable(self) -> None:
        edges = [(0, 0, 2), (0, 1, 10), (0, 1, 4), (1, 2, 2), (0, 2, 10), (3, 4, 1)]
        res = dijkstra(5, edges, 0, directed=False)
        self.assertEqual(res.distances[:3], [0, 4, 6])
        self.assertTrue(res.is_reachable(0))
        self.assertTrue(res.is_reachable(2))
        self.assertFalse(res.is_reachable(3))
        self.assertFalse(res.is_reachable(4))
        self.assertTrue(math.isinf(res.distances[3]))
        self.assertTrue(math.isinf(res.distances[4]))
        self.assertIsNone(res.reconstruct_path(3))
        self.assertIsNone(res.reconstruct_path(4))
        self.assertEqual(res.reconstruct_path(0), [0])
        self.assertEqual(res.reconstruct_path(1), [0, 1])
        self.assertEqual(res.reconstruct_path(2), [0, 1, 2])

    def test_parallel_self_loops_and_zero_weight_cycles(self) -> None:
        edges = [(0, 0, 5), (0, 1, 20), (0, 1, 0), (1, 0, 0), (1, 2, 0)]
        res = dijkstra(3, edges, 0)
        self.assertEqual(res.distances, [0, 0, 0])
        self.assertEqual(res.reconstruct_path(2), [0, 1, 2])

    def test_single_vertex_and_nonzero_source(self) -> None:
        single = dijkstra(1, [], 0)
        self.assertEqual(single.distances, [0])
        self.assertEqual(single.parent, [None])
        self.assertEqual(single.reconstruct_path(0), [0])

        shifted = dijkstra(3, [(2, 0, 1), (0, 1, 2), (2, 1, 10)], source=2)
        self.assertEqual(shifted.source, 2)
        self.assertEqual(shifted.distances, [1, 3, 0])
        self.assertEqual(shifted.reconstruct_path(1), [2, 0, 1])

    def test_large_arbitrary_precision_weights(self) -> None:
        big = 10**400
        res = dijkstra(3, [(0, 1, big), (1, 2, big), (0, 2, 3 * big)], 0)
        self.assertEqual(res.distances[2], 2 * big)

    def test_validation_errors(self) -> None:
        with self.assertRaises(ValueError):
            dijkstra(-1, [], 0)
        with self.assertRaises(ValueError):
            dijkstra(2, [(0, 1, -1)], 0)
        with self.assertRaises(ValueError):
            dijkstra(2, [(0, 1, -1)], 0, directed=False)
        with self.assertRaises(ValueError):
            dijkstra(2, [(0, 1, float("nan"))], 0)  # type: ignore[list-item]
        with self.assertRaises(IndexError):
            dijkstra(0, [], 0)
        with self.assertRaises(IndexError):
            dijkstra(3, [], -1)
        with self.assertRaises(IndexError):
            dijkstra(3, [], 3)
        with self.assertRaises(IndexError):
            dijkstra(3, [(-1, 0, 1)], 0)
        with self.assertRaises(IndexError):
            dijkstra(3, [(3, 0, 1)], 0)
        with self.assertRaises(IndexError):
            dijkstra(3, [(0, -1, 1)], 0)
        with self.assertRaises(IndexError):
            dijkstra(3, [(0, 3, 1)], 0)

        res = dijkstra(2, [(0, 1, 5)], 0)
        with self.assertRaises(IndexError):
            res.is_reachable(-1)
        with self.assertRaises(IndexError):
            res.is_reachable(2)
        with self.assertRaises(IndexError):
            res.reconstruct_path(-1)
        with self.assertRaises(IndexError):
            res.reconstruct_path(2)

        bad_cycle = DijkstraResult(source=0, distances=[0, 1, 2], parent=[None, 2, 1])
        with self.assertRaises(ValueError):
            bad_cycle.reconstruct_path(1)

        broken_chain = DijkstraResult(source=0, distances=[0, 1], parent=[None, None])
        with self.assertRaises(ValueError):
            broken_chain.reconstruct_path(1)


if __name__ == "__main__":
    unittest.main()

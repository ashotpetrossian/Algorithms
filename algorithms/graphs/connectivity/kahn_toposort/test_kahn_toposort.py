"""Unit tests for kahn_toposort."""

import unittest

from kahn_toposort import kahn_toposort


class TestKahnToposort(unittest.TestCase):
    def assert_valid_toposort(self, num_vertices: int, edges: list[tuple[int, int]]) -> list[int]:
        order = kahn_toposort(num_vertices, edges)
        self.assertIsNotNone(order)
        assert order is not None
        self.assertEqual(len(order), num_vertices)
        self.assertEqual(set(order), set(range(num_vertices)))
        pos = {v: i for i, v in enumerate(order)}
        for u, v in edges:
            self.assertLess(pos[u], pos[v])
        return order

    def test_dags_and_deterministic_fifo_order(self) -> None:
        self.assert_valid_toposort(6, [(5, 2), (5, 0), (4, 0), (4, 1), (2, 3), (3, 1)])
        animated = self.assert_valid_toposort(5, [(0, 2), (0, 3), (1, 2), (2, 4), (3, 4)])
        self.assertEqual(animated, [0, 1, 3, 2, 4])

    def test_edge_cases_disconnected_and_parallel_edges(self) -> None:
        self.assertEqual(kahn_toposort(0, []), [])
        self.assertEqual(kahn_toposort(1, []), [0])
        self.assertEqual(kahn_toposort(4, []), [0, 1, 2, 3])

        # Disconnected components + isolated vertex 4
        self.assert_valid_toposort(6, [(1, 0), (3, 2), (2, 5)])

        # Parallel / duplicate edges and generator input
        edges = [(0, 1), (0, 1), (1, 2), (0, 2)]
        self.assertEqual(kahn_toposort(3, (e for e in edges)), [0, 1, 2])

    def test_deep_linear_chain_no_recursion_limit(self) -> None:
        chain_size = 5000
        edges = [(i, i + 1) for i in range(chain_size - 1)]
        order = self.assert_valid_toposort(chain_size, edges)
        self.assertEqual(order, list(range(chain_size)))

    def test_cycle_detection(self) -> None:
        self.assertIsNone(kahn_toposort(1, [(0, 0)]))
        self.assertIsNone(kahn_toposort(2, [(0, 1), (1, 0)]))
        self.assertIsNone(kahn_toposort(3, [(0, 1), (1, 2), (2, 0)]))
        self.assertIsNone(kahn_toposort(3, [(0, 1), (1, 1)]))
        # DAG prefix feeding into a cycle
        self.assertIsNone(kahn_toposort(4, [(0, 1), (1, 2), (2, 3), (3, 1)]))
        # Disconnected DAG + cycle
        self.assertIsNone(kahn_toposort(4, [(0, 1), (2, 3), (3, 2)]))

    def test_bounds_and_validation(self) -> None:
        with self.assertRaises(ValueError):
            kahn_toposort(-1, [])
        with self.assertRaises(IndexError):
            kahn_toposort(3, [(0, 4)])
        with self.assertRaises(IndexError):
            kahn_toposort(3, [(3, 0)])
        with self.assertRaises(IndexError):
            kahn_toposort(3, [(-1, 0)])
        with self.assertRaises(IndexError):
            kahn_toposort(0, [(0, 0)])


if __name__ == "__main__":
    unittest.main()

import unittest
from edmonds_karp import EdmondsKarp


class TestEdmondsKarp(unittest.TestCase):
    def test_avoids_ford_fulkerson_billion_step_trap(self) -> None:
        big = 10**9
        ek = EdmondsKarp(4)
        ek.add_edge(0, 1, big)
        ek.add_edge(0, 2, big)
        ek.add_edge(1, 2, 1)
        ek.add_edge(1, 3, big)
        ek.add_edge(2, 3, big)
        self.assertEqual(ek.max_flow(0, 3), 2 * big)

    def test_backward_residual_cancellation_in_bfs(self) -> None:
        ek = EdmondsKarp(6)
        for u, v, c in [(0, 1, 1), (1, 2, 1), (2, 3, 1), (0, 4, 1), (4, 2, 1), (1, 5, 1), (5, 3, 1)]:
            ek.add_edge(u, v, c)
        self.assertEqual(ek.max_flow(0, 3), 2)

    def test_six_vertex_network_and_min_cut(self) -> None:
        ek = EdmondsKarp(6)
        for u, v, c in [
            (0, 1, 10), (0, 2, 8), (1, 3, 6), (1, 2, 4),
            (2, 4, 9), (3, 5, 8), (4, 3, 5), (4, 5, 7),
        ]:
            ek.add_edge(u, v, c)
        self.assertEqual(ek.max_flow(0, 5), 15)
        self.assertEqual(ek.max_flow(5, 0), 0)
        self.assertEqual(ek.max_flow(0, 5), 15)
        self.assertEqual(ek.min_cut_reachable(0), [True, True, True, False, False, False])

    def test_clrs_disconnected_huge_and_validation(self) -> None:
        clrs = EdmondsKarp(6)
        for u, v, c in [
            (0, 1, 16), (0, 2, 13), (1, 2, 10), (2, 1, 4), (1, 3, 12),
            (3, 2, 9), (2, 4, 14), (4, 3, 7), (3, 5, 20), (4, 5, 4),
        ]:
            clrs.add_edge(u, v, c)
        self.assertEqual(clrs.max_flow(0, 5), 23)

        disc = EdmondsKarp(3)
        disc.add_edge(0, 1, 5)
        self.assertEqual(disc.max_flow(0, 2), 0)

        huge = EdmondsKarp(2)
        huge.add_edge(0, 1, 10**40)
        self.assertEqual(huge.max_flow(0, 1), 10**40)

        empty = EdmondsKarp(0)
        with self.assertRaises(IndexError):
            empty.max_flow(0, 0)
        with self.assertRaises(ValueError):
            EdmondsKarp(-1)
        with self.assertRaises(IndexError):
            clrs.add_edge(0, 6, 1)
        with self.assertRaises(ValueError):
            clrs.add_edge(0, 1, -1)
        with self.assertRaises(ValueError):
            clrs.max_flow(2, 2)
        with self.assertRaises(IndexError):
            clrs.max_flow(0, 6)
        with self.assertRaises(IndexError):
            clrs.min_cut_reachable(6)


if __name__ == "__main__":
    unittest.main()

import unittest
from ford_fulkerson import FordFulkerson


class TestFordFulkerson(unittest.TestCase):
    def test_residual_undo_diamond_and_min_cut(self) -> None:
        ff = FordFulkerson(4)
        ff.add_edge(0, 1, 10)
        ff.add_edge(0, 2, 10)
        ff.add_edge(1, 2, 10)
        ff.add_edge(1, 3, 10)
        ff.add_edge(2, 3, 10)

        self.assertEqual(ff.max_flow(0, 3), 20)
        self.assertEqual(ff.max_flow(3, 0), 0)
        self.assertEqual(ff.max_flow(0, 3), 20)

        reach = ff.min_cut_reachable(0)
        self.assertTrue(reach[0])
        self.assertFalse(reach[3])
        cut_cap = sum(
            e.cap
            for u in range(ff.n)
            if reach[u]
            for e in ff.adj[u]
            if e.cap > 0 and not reach[e.to]
        )
        self.assertEqual(cut_cap, 20)

    def test_clrs_network_and_parallel_edges(self) -> None:
        ff = FordFulkerson(6)
        for u, v, c in [
            (0, 1, 16), (0, 2, 13), (1, 2, 10), (2, 1, 4), (1, 3, 12),
            (3, 2, 9), (2, 4, 14), (4, 3, 7), (3, 5, 20), (4, 5, 4),
        ]:
            ff.add_edge(u, v, c)
        self.assertEqual(ff.max_flow(0, 5), 23)

        par = FordFulkerson(3)
        par.add_edge(0, 0, 99)
        par.add_edge(0, 1, 0)
        par.add_edge(0, 1, 5)
        par.add_edge(0, 1, 7)
        par.add_edge(1, 2, 20)
        self.assertEqual(par.max_flow(0, 2), 12)

    def test_deep_chain_no_recursion_error_and_huge_ints(self) -> None:
        n = 2000
        chain = FordFulkerson(n)
        huge = 10**40
        for i in range(n - 1):
            chain.add_edge(i, i + 1, huge)
        self.assertEqual(chain.max_flow(0, n - 1), huge)

    def test_disconnected_and_validation(self) -> None:
        disc = FordFulkerson(4)
        disc.add_edge(0, 1, 10)
        disc.add_edge(2, 3, 10)
        self.assertEqual(disc.max_flow(0, 3), 0)

        empty = FordFulkerson(0)
        with self.assertRaises(IndexError):
            empty.max_flow(0, 0)
        with self.assertRaises(ValueError):
            FordFulkerson(-1)
        with self.assertRaises(IndexError):
            disc.add_edge(0, 4, 5)
        with self.assertRaises(ValueError):
            disc.add_edge(0, 1, -1)
        with self.assertRaises(ValueError):
            disc.max_flow(0, 0)
        with self.assertRaises(IndexError):
            disc.max_flow(0, 4)
        with self.assertRaises(IndexError):
            disc.min_cut_reachable(4)


if __name__ == "__main__":
    unittest.main()

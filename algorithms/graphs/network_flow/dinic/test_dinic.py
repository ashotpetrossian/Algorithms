import unittest
from dinic import Dinic, OwlHole, Point2D, solve_mice_and_owls


class TestDinic(unittest.TestCase):
    def test_animated_multi_phase_network_and_min_cut(self) -> None:
        d = Dinic(6)
        for u, v, c in [
            (0, 1, 10), (0, 2, 10), (1, 2, 2), (1, 3, 4), (1, 4, 8),
            (2, 4, 9), (3, 5, 10), (4, 3, 6), (4, 5, 10),
        ]:
            d.add_edge(u, v, c)
        self.assertEqual(d.max_flow(0, 5), 19)
        self.assertEqual(d.max_flow(5, 0), 0)
        self.assertEqual(d.max_flow(0, 5), 19)
        self.assertEqual(d.min_cut_reachable(0), [True, False, True, False, False, False])

    def test_clrs_trap_and_cyclic_network(self) -> None:
        clrs = Dinic(6)
        for u, v, c in [
            (0, 1, 16), (0, 2, 13), (1, 2, 10), (2, 1, 4), (1, 3, 12),
            (3, 2, 9), (2, 4, 14), (4, 3, 7), (3, 5, 20), (4, 5, 4),
        ]:
            clrs.add_edge(u, v, c)
        self.assertEqual(clrs.max_flow(0, 5), 23)

        big = 10**9
        trap = Dinic(4)
        for u, v, c in [(0, 1, big), (0, 2, big), (1, 2, 1), (1, 3, big), (2, 3, big)]:
            trap.add_edge(u, v, c)
        self.assertEqual(trap.max_flow(0, 3), 2 * big)

        # Dense 7-vertex cyclic graph forcing reverse augmentations
        cyclic = Dinic(7)
        for u, v, c in [
            (0, 1, 15), (0, 2, 12), (0, 3, 8),
            (1, 2, 5), (1, 4, 9), (2, 4, 7),
            (2, 5, 6), (3, 2, 4), (3, 5, 10),
            (4, 3, 3), (4, 6, 14), (5, 4, 5),
            (5, 6, 13),
        ]:
            cyclic.add_edge(u, v, c)
        self.assertEqual(cyclic.max_flow(0, 6), 27)

    def test_deep_chain_no_recursion_error_and_huge_ints(self) -> None:
        n = 2000
        chain = Dinic(n)
        huge = 10**40
        for i in range(n - 1):
            chain.add_edge(i, i + 1, huge)
        self.assertEqual(chain.max_flow(0, n - 1), huge)

    def test_mice_and_owls_bipartite_matching(self) -> None:
        mice = [
            Point2D(1, 0), Point2D(0, 1), Point2D(8, 1),
            Point2D(12, 0), Point2D(12, 4), Point2D(15, 5),
        ]
        holes = [
            OwlHole(Point2D(1, 1), 1),
            OwlHole(Point2D(10, 2), 2),
            OwlHole(Point2D(14, 5), 1),
        ]
        self.assertEqual(solve_mice_and_owls(mice, holes, 3), 4)

        # Mouse 0 (6,0) reaches both holes and claims (3,4) first; Mouse 1 (0,0) forces rerouting!
        reroute_mice = [Point2D(6, 0), Point2D(0, 0)]
        reroute_holes = [OwlHole(Point2D(3, 4), 1), OwlHole(Point2D(9, 4), 1)]
        self.assertEqual(solve_mice_and_owls(reroute_mice, reroute_holes, 5), 2)
        self.assertEqual(solve_mice_and_owls(reroute_mice, reroute_holes, 4), 0)

        # Zero-capacity hole and large coordinates
        self.assertEqual(solve_mice_and_owls([Point2D(0, 0)], [OwlHole(Point2D(0, 0), 0)], 10), 0)
        big = 10**10
        self.assertEqual(solve_mice_and_owls([Point2D(0, 0)], [OwlHole(Point2D(3 * big, 4 * big), 1)], 5 * big), 1)
        self.assertEqual(solve_mice_and_owls([Point2D(0, 0)], [OwlHole(Point2D(3 * big, 4 * big), 1)], 5 * big - 1), 0)

        self.assertEqual(solve_mice_and_owls([Point2D(2, 2), Point2D(2, 3)], [OwlHole(Point2D(2, 2), 2)], 0), 1)
        self.assertEqual(solve_mice_and_owls([], holes, 3), 0)
        self.assertEqual(solve_mice_and_owls(mice, [], 3), 0)

        with self.assertRaises(ValueError):
            solve_mice_and_owls(mice, holes, -1)
        with self.assertRaises(ValueError):
            solve_mice_and_owls(mice, [OwlHole(Point2D(0, 0), -1)], 3)

    def test_validation(self) -> None:
        d = Dinic(3)
        d.add_edge(0, 1, 5)
        self.assertEqual(d.max_flow(0, 2), 0)

        empty = Dinic(0)
        with self.assertRaises(IndexError):
            empty.max_flow(0, 0)
        with self.assertRaises(ValueError):
            Dinic(-1)
        with self.assertRaises(IndexError):
            d.add_edge(0, 3, 1)
        with self.assertRaises(ValueError):
            d.add_edge(0, 1, -5)
        with self.assertRaises(ValueError):
            d.max_flow(1, 1)
        with self.assertRaises(IndexError):
            d.max_flow(0, 3)
        with self.assertRaises(IndexError):
            d.min_cut_reachable(3)


if __name__ == "__main__":
    unittest.main()

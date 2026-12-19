import unittest
from capacity_scaling import CapacityScaling


class TestCapacityScaling(unittest.TestCase):
    def test_unit_capacity_delta_one_boundary(self) -> None:
        unit_net = CapacityScaling(4)
        for u, v, c in [(0, 1, 1), (1, 3, 1), (0, 2, 1), (2, 3, 1)]:
            unit_net.add_edge(u, v, c)
        self.assertEqual(unit_net.max_flow(0, 3), 2)

        mixed = CapacityScaling(4)
        for u, v, c in [(0, 1, 100), (1, 3, 100), (0, 2, 1), (2, 3, 1)]:
            mixed.add_edge(u, v, c)
        self.assertEqual(mixed.max_flow(0, 3), 101)

    def test_backward_residual_cancellation_at_large_delta(self) -> None:
        cs = CapacityScaling(6)
        for u, v, c in [(0, 1, 16), (1, 2, 16), (2, 3, 16), (0, 4, 16), (4, 2, 16), (1, 5, 16), (5, 3, 16)]:
            cs.add_edge(u, v, c)
        self.assertEqual(cs.max_flow(0, 3), 32)

    def test_avoids_ford_fulkerson_billion_step_trap(self) -> None:
        big = 10**9
        cs = CapacityScaling(4)
        for u, v, c in [(0, 1, big), (0, 2, big), (1, 2, 1), (1, 3, big), (2, 3, big)]:
            cs.add_edge(u, v, c)
        self.assertEqual(cs.max_flow(0, 3), 2 * big)

    def test_animated_six_vertex_network_and_min_cut(self) -> None:
        cs = CapacityScaling(6)
        for u, v, c in [
            (0, 1, 16), (0, 2, 10), (1, 2, 1), (1, 3, 12),
            (2, 4, 11), (3, 4, 4), (3, 5, 10), (4, 5, 13),
        ]:
            cs.add_edge(u, v, c)
        self.assertEqual(cs.max_flow(0, 5), 23)
        self.assertEqual(cs.max_flow(5, 0), 0)
        self.assertEqual(cs.max_flow(0, 5), 23)
        self.assertEqual(cs.min_cut_reachable(0), [True, True, False, False, False, False])

    def test_deep_chain_no_recursion_error(self) -> None:
        n = 2000
        chain = CapacityScaling(n)
        for i in range(n - 1):
            chain.add_edge(i, i + 1, 10**25)
        self.assertEqual(chain.max_flow(0, n - 1), 10**25)

    def test_clrs_empty_huge_and_validation(self) -> None:
        clrs = CapacityScaling(6)
        for u, v, c in [
            (0, 1, 16), (0, 2, 13), (1, 2, 10), (2, 1, 4), (1, 3, 12),
            (3, 2, 9), (2, 4, 14), (4, 3, 7), (3, 5, 20), (4, 5, 4),
        ]:
            clrs.add_edge(u, v, c)
        self.assertEqual(clrs.max_flow(0, 5), 23)

        empty = CapacityScaling(3)
        self.assertEqual(empty.max_flow(0, 2), 0)

        huge = CapacityScaling(2)
        huge.add_edge(0, 1, 10**40)
        self.assertEqual(huge.max_flow(0, 1), 10**40)

        zero = CapacityScaling(0)
        with self.assertRaises(IndexError):
            zero.max_flow(0, 0)
        with self.assertRaises(ValueError):
            CapacityScaling(-1)
        with self.assertRaises(IndexError):
            clrs.add_edge(0, 6, 1)
        with self.assertRaises(ValueError):
            clrs.add_edge(0, 1, -2)
        with self.assertRaises(ValueError):
            clrs.max_flow(1, 1)
        with self.assertRaises(IndexError):
            clrs.max_flow(0, 6)
        with self.assertRaises(IndexError):
            clrs.min_cut_reachable(6)


if __name__ == "__main__":
    unittest.main()

"""Unit tests for articulation_points."""

from collections import deque
import unittest

from articulation_points import find_articulation_points


def _count_components_without(
    num_vertices: int, edges: list[tuple[int, int]], removed: int
) -> int:
    adj: list[list[int]] = [[] for _ in range(num_vertices)]
    for u, v in edges:
        if u == removed or v == removed or u == v:
            continue
        adj[u].append(v)
        adj[v].append(u)

    visited = [False] * num_vertices
    if 0 <= removed < num_vertices:
        visited[removed] = True

    components = 0
    for start in range(num_vertices):
        if visited[start]:
            continue
        components += 1
        visited[start] = True
        queue = deque([start])
        while queue:
            u = queue.popleft()
            for v in adj[u]:
                if not visited[v]:
                    visited[v] = True
                    queue.append(v)
    return components


def _oracle_articulation_points(num_vertices: int, edges: list[tuple[int, int]]) -> list[int]:
    base = _count_components_without(num_vertices, edges, -1)
    return [
        u
        for u in range(num_vertices)
        if _count_components_without(num_vertices, edges, u) > base
    ]


class TestArticulationPoints(unittest.TestCase):
    def test_star_cycle_chain_and_complete(self) -> None:
        self.assertEqual(
            find_articulation_points(6, [(0, 1), (0, 2), (0, 3), (0, 4), (0, 5)]), [0]
        )
        self.assertEqual(find_articulation_points(4, [(0, 1), (1, 2), (2, 3), (3, 0)]), [])
        self.assertEqual(
            find_articulation_points(5, [(0, 1), (1, 2), (2, 3), (3, 4)]), [1, 2, 3]
        )
        k5 = [(i, j) for i in range(5) for j in range(i + 1, 5)]
        self.assertEqual(find_articulation_points(5, k5), [])

    def test_non_root_deduplication_and_back_edges(self) -> None:
        two_lobes = [(0, 1), (1, 2), (2, 3), (3, 4), (4, 2), (2, 5), (5, 6), (6, 2)]
        self.assertEqual(find_articulation_points(7, two_lobes), [1, 2])

        # Child 4 reaches root 0 (low[1] becomes 0), while child 2->3 only reaches 1.
        # Ensures disc[v] (not low[v]) is used on back-edges.
        back_edge_to_cut = [(0, 1), (1, 4), (4, 0), (1, 2), (2, 3), (3, 1)]
        self.assertEqual(find_articulation_points(5, back_edge_to_cut), [1])

    def test_multigraph_self_loops_and_disconnected(self) -> None:
        self.assertEqual(find_articulation_points(0, []), [])
        self.assertEqual(find_articulation_points(4, []), [])
        self.assertEqual(find_articulation_points(1, [(0, 0)]), [])
        self.assertEqual(find_articulation_points(2, [(0, 1), (0, 1)]), [])
        self.assertEqual(
            find_articulation_points(4, [(0, 1), (1, 1), (1, 2), (1, 2), (2, 3)]),
            [1, 2],
        )

        edges = [
            (0, 1), (1, 2), (2, 0), (2, 3), (3, 4), (4, 2),
            (5, 6), (6, 7),
            (8, 9), (8, 10),
        ]
        self.assertEqual(find_articulation_points(11, edges), [2, 6, 8])
        # Verify iterable inputs beyond list are accepted cleanly.
        self.assertEqual(find_articulation_points(11, tuple(edges)), [2, 6, 8])

    def test_deep_chain_no_recursion_error(self) -> None:
        n = 3000
        chain = ((i, i + 1) for i in range(n - 1))
        self.assertEqual(find_articulation_points(n, chain), list(range(1, n - 1)))

    def test_matches_component_counting_oracle(self) -> None:
        cases = [
            (8, [(0, 1), (1, 2), (2, 0), (1, 3), (3, 4), (4, 5), (5, 3), (4, 6), (6, 7)]),
            (9, [(0, 1), (1, 2), (2, 3), (3, 0), (0, 2), (2, 4), (4, 5), (5, 6), (6, 4), (7, 8)]),
            (7, [(0, 1), (0, 2), (1, 2), (0, 3), (3, 4), (0, 5), (5, 6), (6, 5), (3, 3)]),
        ]
        for n, edges in cases:
            self.assertEqual(
                find_articulation_points(n, edges),
                _oracle_articulation_points(n, edges),
            )

    def test_bounds_and_validation(self) -> None:
        with self.assertRaises(ValueError):
            find_articulation_points(-1, [])
        for n, bad_edges in [
            (0, [(0, 0)]),
            (3, [(0, 3)]),
            (3, [(3, 0)]),
            (3, [(-1, 0)]),
            (3, [(0, -1)]),
        ]:
            with self.assertRaises(IndexError):
                find_articulation_points(n, bad_edges)


if __name__ == "__main__":
    unittest.main()

"""Unit tests for bridges."""

from collections import deque
import random
import unittest

from bridges import find_bridges


def _count_components(n: int, edges: list[tuple[int, int]], skip_idx: int) -> int:
    adj: list[list[int]] = [[] for _ in range(n)]
    for idx, (u, v) in enumerate(edges):
        if idx == skip_idx:
            continue
        adj[u].append(v)
        adj[v].append(u)

    visited = [False] * n
    components = 0
    for start in range(n):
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


class TestBridges(unittest.TestCase):
    def test_classic_bridges_and_cycles(self) -> None:
        edges = [(0, 1), (1, 2), (2, 0), (2, 3), (3, 4), (4, 5), (5, 3)]
        self.assertEqual(find_bridges(6, edges), [(2, 3)])
        self.assertEqual(find_bridges(4, [(0, 1), (1, 2), (2, 3), (3, 0)]), [])
        self.assertEqual(find_bridges(4, [(0, 1), (1, 2), (2, 3)]), [(0, 1), (1, 2), (2, 3)])

    def test_parallel_edges_and_self_loops(self) -> None:
        # Parallel edges between 0 and 1 are NOT a bridge
        self.assertEqual(find_bridges(3, [(0, 1), (0, 1), (1, 2)]), [(1, 2)])
        self.assertEqual(find_bridges(2, [(0, 1), (1, 0)]), [])
        self.assertEqual(
            find_bridges(4, [(0, 1), (0, 1), (1, 0), (1, 2), (2, 2), (2, 3), (3, 2)]),
            [(1, 2)],
        )

    def test_bowtie_and_disconnected_canonical_sorting(self) -> None:
        bowtie = [(0, 1), (1, 2), (2, 0), (2, 3), (3, 4), (4, 2)]
        self.assertEqual(find_bridges(5, bowtie), [])

        disconnected = ((9, 8), (8, 7), (5, 4), (1, 2), (2, 3), (3, 1))
        self.assertEqual(find_bridges(10, (e for e in disconnected)), [(4, 5), (7, 8), (8, 9)])

    def test_deep_chain_iterative_dfs(self) -> None:
        # Exceeds Python's default recursion limit (~1000) to verify iterative DFS.
        n = 5000
        edges = [(i + 1, i) for i in range(n - 1)]
        expected = [(i, i + 1) for i in range(n - 1)]
        self.assertEqual(find_bridges(n, edges), expected)

    def test_matches_brute_force_random_multigraphs(self) -> None:
        rng = random.Random(42)
        for _ in range(40):
            n = rng.randint(1, 10)
            m = rng.randint(0, 20)
            edges = [(rng.randrange(n), rng.randrange(n)) for _ in range(m)]
            base = _count_components(n, edges, -1)
            expected = sorted(
                (min(u, v), max(u, v))
                for idx, (u, v) in enumerate(edges)
                if _count_components(n, edges, idx) > base
            )
            self.assertEqual(find_bridges(n, edges), expected)

    def test_bounds_and_validation(self) -> None:
        self.assertEqual(find_bridges(0, []), [])
        self.assertEqual(find_bridges(1, [(0, 0)]), [])
        self.assertEqual(find_bridges(2, [(0, 0)]), [])
        with self.assertRaises(ValueError):
            find_bridges(-1, [])
        for bad_n, bad_edges in [
            (0, [(0, 0)]),
            (3, [(0, 5)]),
            (3, [(5, 0)]),
            (3, [(-1, 0)]),
            (3, [(0, -1)]),
        ]:
            with self.assertRaises(IndexError):
                find_bridges(bad_n, bad_edges)


if __name__ == "__main__":
    unittest.main()

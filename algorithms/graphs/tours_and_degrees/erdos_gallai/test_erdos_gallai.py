import unittest
from erdos_gallai import is_graphical_sequence


def havel_hakimi_oracle(degrees: list[int]) -> bool:
    deg = list(degrees)
    while True:
        deg.sort(reverse=True)
        while deg and deg[-1] == 0:
            deg.pop()
        if not deg:
            return True
        d = deg.pop(0)
        if d < 0 or d > len(deg):
            return False
        for i in range(d):
            deg[i] -= 1
            if deg[i] < 0:
                return False


class TestErdosGallai(unittest.TestCase):
    def test_valid_sequences(self) -> None:
        self.assertTrue(is_graphical_sequence([]))
        self.assertTrue(is_graphical_sequence([0]))
        self.assertTrue(is_graphical_sequence([0, 0, 0, 0]))
        self.assertTrue(is_graphical_sequence([1, 1]))
        self.assertTrue(is_graphical_sequence([2, 2, 2]))
        self.assertTrue(is_graphical_sequence([3, 3, 2, 2]))
        self.assertTrue(is_graphical_sequence([2, 4, 2, 3, 2, 3]))
        self.assertTrue(is_graphical_sequence([5, 5, 3, 3, 2, 2]))
        self.assertTrue(is_graphical_sequence([4, 1, 1, 1, 1]))
        self.assertTrue(is_graphical_sequence([3, 3, 3, 3, 0, 0]))
        self.assertTrue(is_graphical_sequence((3, 3, 2, 2)))
        self.assertTrue(is_graphical_sequence(range(0)))

    def test_negative_and_out_of_bounds(self) -> None:
        self.assertFalse(is_graphical_sequence([-2, -2]))
        self.assertFalse(is_graphical_sequence([2, 2, -2, 0]))
        self.assertFalse(is_graphical_sequence([-1, 1]))
        self.assertFalse(is_graphical_sequence([3, 1, 1]))
        self.assertFalse(is_graphical_sequence([1]))
        self.assertFalse(is_graphical_sequence([0, 5, 2, 2]))
        self.assertFalse(is_graphical_sequence([2, 2, 10**9]))
        self.assertFalse(is_graphical_sequence([-(10**9), 0]))

    def test_odd_sum_and_inequality_failures(self) -> None:
        self.assertFalse(is_graphical_sequence([2, 1, 0]))
        self.assertFalse(is_graphical_sequence([3, 3, 3, 1]))
        self.assertFalse(is_graphical_sequence([1, 3, 3, 3]))
        self.assertFalse(is_graphical_sequence([3, 3, 1, 1]))
        self.assertFalse(is_graphical_sequence([4, 4, 4, 2, 0]))
        self.assertFalse(is_graphical_sequence([4, 4, 4, 4, 1, 1]))
        self.assertFalse(is_graphical_sequence([5, 5, 5, 5, 3, 3]))
        self.assertFalse(is_graphical_sequence([3, 5, 5, 5, 5, 3]))
        self.assertFalse(is_graphical_sequence([5, 5, 3, 2, 2, 1]))

    def test_does_not_mutate_input(self) -> None:
        seq = [1, 3, 2, 2, 2]
        self.assertTrue(is_graphical_sequence(seq))
        self.assertEqual(seq, [1, 3, 2, 2, 2])

    def test_exhaustive_agreement_with_havel_hakimi(self) -> None:
        for n in range(1, 7):
            seq = [0] * n

            def dfs(idx: int, max_val: int) -> None:
                if idx == n:
                    expected = havel_hakimi_oracle(seq)
                    self.assertEqual(is_graphical_sequence(seq), expected)
                    self.assertEqual(is_graphical_sequence(list(reversed(seq))), expected)
                    return
                for v in range(max_val + 1):
                    seq[idx] = v
                    dfs(idx + 1, v)

            dfs(0, n - 1)

    def test_large_graphs(self) -> None:
        n = 20000
        self.assertTrue(is_graphical_sequence([n - 1] * n))
        self.assertTrue(is_graphical_sequence([n - 1] + [1] * (n - 1)))
        self.assertFalse(is_graphical_sequence([n - 1, n - 1] + [1] * (n - 2)))


if __name__ == "__main__":
    unittest.main()

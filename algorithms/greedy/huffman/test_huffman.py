"""Unit tests for huffman."""

import unittest

from huffman import HuffmanCodec


class TestHuffmanCodec(unittest.TestCase):
    def test_empty_single_and_two_symbols(self) -> None:
        empty = HuffmanCodec("")
        self.assertTrue(empty.empty)
        self.assertEqual(empty.code_table, {})
        self.assertEqual(empty.encode(""), "")
        self.assertEqual(empty.decode(""), "")
        with self.assertRaises(ValueError):
            empty.encode("a")
        with self.assertRaises(ValueError):
            empty.decode("0")

        single = HuffmanCodec("aaaaa")
        self.assertFalse(single.empty)
        self.assertEqual(single.code_table, {"a": "0"})
        self.assertEqual(single.encode(""), "")
        self.assertEqual(single.decode(""), "")
        self.assertEqual(single.encode("aaaaa"), "00000")
        self.assertEqual(single.decode("00000"), "aaaaa")
        with self.assertRaises(ValueError):
            single.decode("1")
        with self.assertRaises(ValueError):
            single.decode("01")

        two = HuffmanCodec("ab")
        self.assertEqual(two.decode(two.encode("ab")), "ab")
        self.assertEqual(two.decode(two.encode("bababa")), "bababa")

        trained = HuffmanCodec("aaabbc")
        self.assertEqual(trained.decode(trained.encode("cab")), "cab")
        tbl_copy = trained.code_table
        tbl_copy["a"] = "999"
        self.assertNotEqual(trained.code_table["a"], "999")

    def test_clrs_optimal_length_and_prefix_free(self) -> None:
        freqs = {"a": 45, "b": 13, "c": 12, "d": 16, "e": 9, "f": 5}
        clrs = "".join(ch * n for ch, n in freqs.items())
        codec = HuffmanCodec(clrs)
        table = codec.code_table
        self.assertEqual(set(table.keys()), set(freqs.keys()))
        for c1, s1 in table.items():
            self.assertTrue(len(s1) > 0 and set(s1) <= {"0", "1"})
            for c2, s2 in table.items():
                if c1 != c2:
                    self.assertFalse(s2.startswith(s1))
                    if freqs[c1] > freqs[c2]:
                        self.assertLessEqual(len(s1), len(s2))
        bits = codec.encode(clrs)
        self.assertEqual(len(bits), 224)
        self.assertEqual(codec.decode(bits), clrs)

        fib = (
            "a" * 1 + "b" * 1 + "c" * 2 + "d" * 3 + "e" * 5
            + "f" * 8 + "g" * 13 + "h" * 21 + "i" * 34
        )
        fib_codec = HuffmanCodec(fib)
        fib_tbl = fib_codec.code_table
        self.assertEqual(len(fib_tbl["i"]), 1)
        self.assertEqual(len(fib_tbl["a"]), 8)
        self.assertEqual(len(fib_tbl["b"]), 8)
        self.assertEqual(fib_codec.decode(fib_codec.encode(fib)), fib)

    def test_all_byte_range_and_unicode(self) -> None:
        all_256 = "".join(chr(b) * ((b % 7) + 1) for b in range(256))
        codec = HuffmanCodec(all_256)
        table = codec.code_table
        self.assertEqual(len(table), 256)
        for c1, s1 in table.items():
            for c2, s2 in table.items():
                if c1 != c2:
                    self.assertFalse(s2.startswith(s1))
        self.assertEqual(codec.decode(codec.encode(all_256)), all_256)

        unicode_sample = "αααββγ\x00\xff🚀"
        u_codec = HuffmanCodec(unicode_sample)
        self.assertEqual(u_codec.decode(u_codec.encode(unicode_sample)), unicode_sample)

    def test_invalid_inputs(self) -> None:
        codec = HuffmanCodec("abracadabra")
        with self.assertRaises(ValueError):
            codec.encode("z")
        with self.assertRaises(ValueError):
            codec.encode("aaaz")
        with self.assertRaises(ValueError):
            codec.decode("0102")
        table = codec.code_table
        longest = max(table.values(), key=len)
        truncated = longest[:-1]
        with self.assertRaises(ValueError):
            codec.decode(truncated)
        with self.assertRaises(ValueError):
            codec.decode(table["a"] + truncated)


if __name__ == "__main__":
    unittest.main()

"""Optimal prefix-free Huffman Coding (encoder & decoder)."""

from __future__ import annotations

import heapq
from collections import Counter
from dataclasses import dataclass
from typing import Optional


@dataclass
class _Node:
    freq: int
    symbol: Optional[str] = None
    left: Optional[_Node] = None
    right: Optional[_Node] = None

    @property
    def is_leaf(self) -> bool:
        return self.left is None and self.right is None


class HuffmanCodec:
    """Builds a deterministic optimal prefix-free Huffman tree from a sample string."""

    def __init__(self, sample: str) -> None:
        self._root: Optional[_Node] = None
        self._codes: dict[str, str] = {}
        self._build_tree(sample)

    @property
    def empty(self) -> bool:
        """Return True when the codec was built on an empty sample."""
        return self._root is None

    @property
    def code_table(self) -> dict[str, str]:
        """Return a copy of the symbol-to-bitstring mapping."""
        return dict(self._codes)

    def encode(self, text: str) -> str:
        """Encode text into a binary '0'/'1' string using the built prefix codes."""
        if not text:
            return ""
        if self._root is None:
            raise ValueError("HuffmanCodec.encode: codec built on empty sample")
        parts: list[str] = []
        for ch in text:
            code = self._codes.get(ch)
            if code is None:
                raise ValueError(f"HuffmanCodec.encode: unknown symbol {ch!r}")
            parts.append(code)
        return "".join(parts)

    def decode(self, bits: str) -> str:
        """Decode a binary '0'/'1' string back into the original text."""
        if not bits:
            return ""
        if self._root is None:
            raise ValueError("HuffmanCodec.decode: codec built on empty sample")

        if self._root.is_leaf:
            if any(b != "0" for b in bits):
                raise ValueError("HuffmanCodec.decode: invalid bit for single-symbol tree")
            assert self._root.symbol is not None
            return self._root.symbol * len(bits)

        out: list[str] = []
        cur: Optional[_Node] = self._root
        for bit in bits:
            if bit == "0":
                cur = cur.left
            elif bit == "1":
                cur = cur.right
            else:
                raise ValueError(f"HuffmanCodec.decode: non-binary char {bit!r}")
            if cur is None:
                raise ValueError("HuffmanCodec.decode: corrupted bitstream")
            if cur.is_leaf:
                assert cur.symbol is not None
                out.append(cur.symbol)
                cur = self._root

        if cur is not self._root:
            raise ValueError("HuffmanCodec.decode: truncated bitstream")
        return "".join(out)

    def _build_tree(self, sample: str) -> None:
        if not sample:
            return
        counts = Counter(sample)
        heap: list[tuple[int, int, _Node]] = []
        order = 0
        # Sort symbols so equal-frequency tie-breaking matches C++ unsigned byte order.
        for ch in sorted(counts.keys()):
            node = _Node(freq=counts[ch], symbol=ch)
            heapq.heappush(heap, (node.freq, order, node))
            order += 1

        while len(heap) > 1:
            _, _, left = heapq.heappop(heap)
            _, _, right = heapq.heappop(heap)
            merged = _Node(freq=left.freq + right.freq, left=left, right=right)
            heapq.heappush(heap, (merged.freq, order, merged))
            order += 1

        self._root = heap[0][2]
        self._assign_codes(self._root, [])

    def _assign_codes(self, node: _Node, path: list[str]) -> None:
        if node.is_leaf:
            assert node.symbol is not None
            self._codes[node.symbol] = "".join(path) if path else "0"
            return
        assert node.left is not None and node.right is not None
        path.append("0")
        self._assign_codes(node.left, path)
        path.pop()
        path.append("1")
        self._assign_codes(node.right, path)
        path.pop()

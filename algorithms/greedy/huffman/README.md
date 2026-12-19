# Huffman Coding (Optimal Prefix-Free Compression)

Constructs a minimum-cost prefix-free binary code for a symbol frequency distribution in $O(n + k \log k)$ time using a min-heap (where $n$ is the sample length and $k$ is the alphabet size, $k \le 256$ for 8-bit bytes).

![Huffman coding tree animation](animation.svg)

---

## Core Idea

1. Count symbol frequencies across the sample and insert each active symbol as a leaf node into a min-heap keyed by `(frequency, order)`.
2. Repeatedly pop the **two lowest-frequency** nodes $x, y$, merge them into a parent node with frequency $f(x) + f(y)$, and push the parent back until 1 root remains.
3. Assign `'0'` to left edges and `'1'` to right edges (or `"0"` when $k = 1$). Every symbol sits at a **leaf**, so no codeword can ever be a prefix of another codeword, enabling unambiguous bit-by-bit decoding.

---

## Proof of Optimality

Let $B(T) = \sum_{c \in C} f(c) \cdot d_T(c)$ be the total encoded bit length of a binary prefix tree $T$ for $|C| \ge 2$. Every internal node of an optimal tree $T^*$ must have two children (contracting a single-child internal node strictly decreases cost for positive-frequency leaves), so any deepest leaf $a$ at depth $d_{\max}$ has a sibling leaf $b$ also at depth $d_{\max}$.

1. **Greedy-Choice Property:** Let $x, y \in C$ be two symbols with the lowest frequencies ($f(x) \le f(a)$ and $f(y) \le f(b)$). Swapping $x \leftrightarrow a$ in $T^*$ yields $T''$ with:
   $$B(T'') - B(T^*) = \bigl(f(a) - f(x)\bigr)\bigl(d_{T^*}(x) - d_{T^*}(a)\bigr) \le 0$$
   because $f(a) - f(x) \ge 0$ and $d_{T^*}(a) = d_{\max} \ge d_{T^*}(x)$. Next, swapping $y \leftrightarrow b$ in $T''$ (or $y \leftrightarrow a$ if $x = b$) yields $T'$ with $B(T') \le B(T'') \le B(T^*)$. Thus an optimal prefix tree exists in which $x$ and $y$ are maximum-depth siblings.
2. **Optimal Substructure (Induction on $|C|$):** Merging siblings $x, y$ into a super-symbol $z$ with $f(z) = f(x) + f(y)$ gives a bijection between trees on $C$ with siblings $(x, y)$ and trees $T_z$ on $(C \setminus \{x, y\}) \cup \{z\}$ satisfying:
   $$B(T) = B(T_z) + f(x) + f(y)$$
   By induction on $|C|$, minimizing $B(T_z)$ on $|C| - 1$ symbols directly minimizes $B(T)$, so Huffman's greedy construction is globally optimal.

---

## Complexity

| Operation | Time | Auxiliary Space |
| :--- | :--- | :--- |
| **Build Tree** | $O(n + k \log k)$ | $O(k)$ |
| **Encode** | $O(m + L_{\text{bits}})$ | $O(k)$ |
| **Decode** | $O(L_{\text{bits}})$ | $O(k)$ |

*Here $n$ is the training sample size, $k$ is the number of distinct symbols ($k \le 256$ in C++), $m$ is the encoded message length, and $L_{\text{bits}}$ is the encoded bitstream length. For 8-bit bytes, building the tree is $O(n)$.*

---

## Edge Cases & Design Notes

- **Empty Sample (`""`):** Builds an empty codec (`empty() == true`); encoding/decoding `""` returns `""`, while non-empty inputs raise an error.
- **Single-Symbol Alphabet:** Assigns codeword `"0"` to the sole symbol and rejects any `'1'` bit during decoding.
- **Deterministic Tie-Breaking:** Ties in frequency break deterministically by insertion order (ascending unsigned byte / code point order for leaves, then merge creation order).
- **Zero `shared_ptr` Overhead:** C++23 [`huffman.hpp`](huffman.hpp) manages all tree nodes via a flat build pool and `std::unique_ptr` ownership.

---

## Usage Guidance

**C++23 ([`huffman.hpp`](huffman.hpp)):**
```cpp
#include "algorithms/greedy/huffman/huffman.hpp"

algo::greedy::HuffmanCodec codec("abracadabra");
const auto bits = codec.encode("abracadabra");
const auto text = codec.decode(bits); // "abracadabra"
```

**Python 3 ([`huffman.py`](huffman.py)):**
```python
from huffman import HuffmanCodec

codec = HuffmanCodec("abracadabra")
bits = codec.encode("abracadabra")
text = codec.decode(bits)  # "abracadabra"
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R Huffman --output-on-failure
python -m unittest discover -s algorithms/greedy/huffman
```

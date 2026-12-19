# Algorithms — Modern C++23 & Python 3 Library

[![Algorithms CI](https://github.com/ashotpetrossian/Algorithms/actions/workflows/ci.yml/badge.svg)](https://github.com/ashotpetrossian/Algorithms/actions/workflows/ci.yml)

A clean, self-contained library of **22 classic algorithms** across Number Theory, Greedy Coding, Strings, and Graph Theory — plus an interactive **A\* vs Dijkstra Pathfinding Visualizer**.

Every single algorithm lives in its own directory under `algorithms/<category>/<name>/` with **6 synchronized artifacts**:
- **`<algo>.hpp`** — Header-only C++23 implementation (`namespace algo::<category>`), warning-free, bounds-checked, zero `std::cout` side effects
- **`<algo>.py`** — Idiomatic Python 3 implementation with type hints and exact behavioral parity
- **`<algo>_test.cpp`** — Dedicated GoogleTest suite (edge cases, error checks, stress/oracle cross-checks)
- **`test_<algo>.py`** — Dedicated Python `unittest` suite
- **`animation.svg`** — Self-playing looping SVG animation embedded directly in the algorithm's guide
- **`README.md`** — Intuition, formal proof of correctness, Big-O complexity, and usage guidance

---

## Repository Structure

```text
Algorithms/
├── algorithms/
│   ├── graphs/                 # 11 graph & shortest-path algorithms
│   ├── greedy/                 # Huffman coding
│   ├── numbers/                # 6 number-theory & combinatorics algorithms
│   └── strings/                # 4 string matching & expression parsing algorithms
├── pathfinding_visualizer/     # Interactive Tkinter A* vs Dijkstra desktop visualizer
├── .github/workflows/ci.yml    # Multi-OS C++23, ASan/UBSan, Python & SVG CI
├── CMakeLists.txt
└── README.md
```

---

## Algorithm Catalog (22 / 22)

### Numbers (6)

| Algorithm | C++23 | Python 3 | Time | Space | Guide & Animation |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Binary Exponentiation** | [`binary_exponentiation.hpp`](algorithms/numbers/binary_exponentiation/binary_exponentiation.hpp) | [`binary_exponentiation.py`](algorithms/numbers/binary_exponentiation/binary_exponentiation.py) | $O(\log n)$ | $O(1)$ | [Guide + SVG](algorithms/numbers/binary_exponentiation/README.md) |
| **Binomial Coefficient** | [`binomial_coefficient.hpp`](algorithms/numbers/binomial_coefficient/binomial_coefficient.hpp) | [`binomial_coefficient.py`](algorithms/numbers/binomial_coefficient/binomial_coefficient.py) | $O(\min(k, n-k))$ | $O(1)$ | [Guide + SVG](algorithms/numbers/binomial_coefficient/README.md) |
| **Factorials & Mod Inverse** | [`factorials_mod_inverse.hpp`](algorithms/numbers/factorials_mod_inverse/factorials_mod_inverse.hpp) | [`factorials_mod_inverse.py`](algorithms/numbers/factorials_mod_inverse/factorials_mod_inverse.py) | $O(N)$ precomp / $O(1)$ query | $O(N)$ | [Guide + SVG](algorithms/numbers/factorials_mod_inverse/README.md) |
| **GCD & Extended Euclidean** | [`gcd_euclidean.hpp`](algorithms/numbers/gcd_euclidean/gcd_euclidean.hpp) | [`gcd_euclidean.py`](algorithms/numbers/gcd_euclidean/gcd_euclidean.py) | $O(\log \min(a,b))$ | $O(1)$ | [Guide + SVG](algorithms/numbers/gcd_euclidean/README.md) |
| **Prime Factorization** | [`prime_factorization.hpp`](algorithms/numbers/prime_factorization/prime_factorization.hpp) | [`prime_factorization.py`](algorithms/numbers/prime_factorization/prime_factorization.py) | $O(\sqrt{n})$ | $O(\log n)$ | [Guide + SVG](algorithms/numbers/prime_factorization/README.md) |
| **Sieve of Eratosthenes** | [`sieve_of_eratosthenes.hpp`](algorithms/numbers/sieve_of_eratosthenes/sieve_of_eratosthenes.hpp) | [`sieve_of_eratosthenes.py`](algorithms/numbers/sieve_of_eratosthenes/sieve_of_eratosthenes.py) | $O(n \log \log n)$ | $O(n)$ | [Guide + SVG](algorithms/numbers/sieve_of_eratosthenes/README.md) |

### Greedy (1)

| Algorithm | C++23 | Python 3 | Time | Space | Guide & Animation |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Huffman Coding** | [`huffman.hpp`](algorithms/greedy/huffman/huffman.hpp) | [`huffman.py`](algorithms/greedy/huffman/huffman.py) | $O(n + \Sigma \log \Sigma)$ | $O(\Sigma)$ | [Guide + SVG](algorithms/greedy/huffman/README.md) |

### Strings (4)

| Algorithm | C++23 | Python 3 | Time | Space | Guide & Animation |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Knuth–Morris–Pratt (KMP)** | [`kmp.hpp`](algorithms/strings/kmp/kmp.hpp) | [`kmp.py`](algorithms/strings/kmp/kmp.py) | $O(n + m)$ | $O(m)$ | [Guide + SVG](algorithms/strings/kmp/README.md) |
| **Z-Algorithm** | [`z_algorithm.hpp`](algorithms/strings/z_algorithm/z_algorithm.hpp) | [`z_algorithm.py`](algorithms/strings/z_algorithm/z_algorithm.py) | $O(n + m)$ | $O(n + m)$ | [Guide + SVG](algorithms/strings/z_algorithm/README.md) |
| **Shunting-Yard Parser** | [`shunting_yard.hpp`](algorithms/strings/shunting_yard/shunting_yard.hpp) | [`shunting_yard.py`](algorithms/strings/shunting_yard/shunting_yard.py) | $O(n)$ | $O(n)$ | [Guide + SVG](algorithms/strings/shunting_yard/README.md) |
| **Lexicographically Largest Suffix** | [`largest_suffix.hpp`](algorithms/strings/largest_suffix/largest_suffix.hpp) | [`largest_suffix.py`](algorithms/strings/largest_suffix/largest_suffix.py) | $O(n)$ | $O(1)$ | [Guide + SVG](algorithms/strings/largest_suffix/README.md) |

### Graphs (11)

| Algorithm | C++23 | Python 3 | Time | Space | Guide & Animation |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Articulation Points (Tarjan)** | [`articulation_points.hpp`](algorithms/graphs/articulation_points/articulation_points.hpp) | [`articulation_points.py`](algorithms/graphs/articulation_points/articulation_points.py) | $O(V + E)$ | $O(V + E)$ | [Guide + SVG](algorithms/graphs/articulation_points/README.md) |
| **Bridges (Tarjan)** | [`bridges.hpp`](algorithms/graphs/bridges/bridges.hpp) | [`bridges.py`](algorithms/graphs/bridges/bridges.py) | $O(V + E)$ | $O(V + E)$ | [Guide + SVG](algorithms/graphs/bridges/README.md) |
| **Strongly Connected Components (Tarjan)** | [`tarjan_scc.hpp`](algorithms/graphs/tarjan_scc/tarjan_scc.hpp) | [`tarjan_scc.py`](algorithms/graphs/tarjan_scc/tarjan_scc.py) | $O(V + E)$ | $O(V + E)$ | [Guide + SVG](algorithms/graphs/tarjan_scc/README.md) |
| **Topological Sort (Kahn)** | [`kahn_toposort.hpp`](algorithms/graphs/kahn_toposort/kahn_toposort.hpp) | [`kahn_toposort.py`](algorithms/graphs/kahn_toposort/kahn_toposort.py) | $O(V + E)$ | $O(V + E)$ | [Guide + SVG](algorithms/graphs/kahn_toposort/README.md) |
| **All-Pairs Shortest Paths (Floyd–Warshall)** | [`floyd_warshall.hpp`](algorithms/graphs/floyd_warshall/floyd_warshall.hpp) | [`floyd_warshall.py`](algorithms/graphs/floyd_warshall/floyd_warshall.py) | $O(V^3)$ | $O(V^2)$ | [Guide + SVG](algorithms/graphs/floyd_warshall/README.md) |
| **Eulerian Path & Cycle (Hierholzer)** | [`eulerian_path_cycle.hpp`](algorithms/graphs/eulerian_path_cycle/eulerian_path_cycle.hpp) | [`eulerian_path_cycle.py`](algorithms/graphs/eulerian_path_cycle/eulerian_path_cycle.py) | $O(V + E)$ | $O(V + E)$ | [Guide + SVG](algorithms/graphs/eulerian_path_cycle/README.md) |
| **Hamiltonian Path & Cycle (Bitmask DP)** | [`hamiltonian_path_cycle.hpp`](algorithms/graphs/hamiltonian_path_cycle/hamiltonian_path_cycle.hpp) | [`hamiltonian_path_cycle.py`](algorithms/graphs/hamiltonian_path_cycle/hamiltonian_path_cycle.py) | $O(n^2 \cdot 2^n)$ | $O(n \cdot 2^n)$ | [Guide + SVG](algorithms/graphs/hamiltonian_path_cycle/README.md) |
| **Traveling Salesman Problem (Held–Karp)** | [`tsp_solver.hpp`](algorithms/graphs/tsp_solver/tsp_solver.hpp) | [`tsp_solver.py`](algorithms/graphs/tsp_solver/tsp_solver.py) | $O(n^2 \cdot 2^{n-1})$ | $O(n \cdot 2^n)$ | [Guide + SVG](algorithms/graphs/tsp_solver/README.md) |
| **Erdős–Gallai Degree Sequence** | [`erdos_gallai.hpp`](algorithms/graphs/erdos_gallai/erdos_gallai.hpp) | [`erdos_gallai.py`](algorithms/graphs/erdos_gallai/erdos_gallai.py) | $O(n)$ | $O(n)$ | [Guide + SVG](algorithms/graphs/erdos_gallai/README.md) |
| **Dijkstra Shortest Paths** | [`dijkstra.hpp`](algorithms/graphs/dijkstra/dijkstra.hpp) | [`dijkstra.py`](algorithms/graphs/dijkstra/dijkstra.py) | $O((V + E)\log V)$ | $O(V + E)$ | [Guide + SVG](algorithms/graphs/dijkstra/README.md) |
| **A\* Best-First Search** | [`astar.hpp`](algorithms/graphs/astar/astar.hpp) | [`astar.py`](algorithms/graphs/astar/astar.py) | $O((V + E)\log V)$ | $O(V + E)$ | [Guide + SVG](algorithms/graphs/astar/README.md) |

---

## Interactive Pathfinding Visualizer (A\* & Dijkstra)

An interactive zero-dependency desktop window ([`pathfinding_visualizer/`](pathfinding_visualizer/)) lets you draw walls, switch between **A\* (Manhattan)** and **Dijkstra (h = 0)** on the exact same map, step through priority-queue expansions one node at a time, watch the robot walk the optimal path, and compare live metrics (`Expanded Nodes`, `Peak Frontier`, `Path Cost`, `CPU Time`, `% Nodes Saved`).

```bash
python pathfinding_visualizer/main.py
```

See [`pathfinding_visualizer/README.md`](pathfinding_visualizer/README.md) for controls, map presets, keyboard shortcuts, and automated GUI/solver tests.

---

## Quick Start & Testing

### C++23 + GoogleTest (CMake 3.24+)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Run a single algorithm's GoogleTest suite by name:
```bash
ctest --test-dir build -R Dijkstra --output-on-failure
```

### Python 3 (`unittest`, zero external dependencies)

Run a single algorithm's test suite or the visualizer's test suite:
```bash
python -m unittest discover -s algorithms/graphs/dijkstra -v
python -m unittest discover -s pathfinding_visualizer -v
```

Run all 22 algorithm Python test suites:
```bash
python -c "import pathlib, subprocess, sys; [sys.exit(rc) for r in ('numbers','greedy','strings','graphs') for p in sorted((pathlib.Path('algorithms') / r).iterdir()) if p.is_dir() and (rc := subprocess.call([sys.executable, '-m', 'unittest', 'discover', '-s', str(p)])) != 0]"
```

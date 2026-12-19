# Dijkstra's Shunting-Yard Algorithm

Converts infix mathematical expressions (e.g. `3 + 4 * (2 ^ 3 - 1)`) into unambiguous **Reverse Polish Notation (postfix)** in **$O(n)$** time and **$O(n)$** space, and evaluates the resulting postfix token stream.

![Dijkstra's Shunting-Yard animation](animation.svg)

---

## Core Idea

Think of a railroad shunting yard where tokens enter from the left:
- **Numbers & Identifiers** (`3`, `12.5`, `.5`, `alpha_1`) pass straight onto the **output queue**.
- **Operators** detour onto an **operator stack** according to precedence and associativity:

| Operator | Precedence | Associativity | Pop condition before pushing `op` |
| :--- | :---: | :---: | :--- |
| `+`, `-` | 1 | Left | Pop top while `prec(top) >= prec(op)` |
| `*`, `/` | 2 | Left | Pop top while `prec(top) >= prec(op)` |
| `^` | 3 | Right | Pop top only while `prec(top) > prec(op)` |

- **`(`** is pushed as a scope barrier that prevents inner operators from popping outer ones.
- **`')'`** pops and emits operators until the matching **`'('`** is found and discarded.
- At end of input, remaining stacked operators are popped in LIFO order to the output queue.

---

## Walkthrough: `3 + 4 * (2 ^ 3 - 1)`

| Input Token | Action | Operator Stack (bottom → top) | Output Queue (RPN) |
| :--- | :--- | :--- | :--- |
| `3` | Emit operand | `[]` | `3` |
| `+` | Stack empty → push `+` (prec 1) | `[+]` | `3` |
| `4` | Emit operand | `[+]` | `3 4` |
| `*` | `prec(*) = 2 > 1` → push `*` | `[+, *]` | `3 4` |
| `(` | Push scope barrier `(` | `[+, *, (]` | `3 4` |
| `2` | Emit operand | `[+, *, (]` | `3 4 2` |
| `^` | Top is `(` → push `^` (prec 3, right) | `[+, *, (, ^]` | `3 4 2` |
| `3` | Emit operand | `[+, *, (, ^]` | `3 4 2 3` |
| `-` | Pop `^` (`3 >= 1`), stop at `(`, push `-` | `[+, *, (, -]` | `3 4 2 3 ^` |
| `1` | Emit operand | `[+, *, (, -]` | `3 4 2 3 ^ 1` |
| `)` | Pop `-`, discard matching `(` | `[+, *]` | `3 4 2 3 ^ 1 -` |
| `EOF` | Flush stack (`*`, then `+`) | `[]` | `3 4 2 3 ^ 1 - * +` |

Evaluating `3 4 2 3 ^ 1 - * +` left-to-right: $2^3 = 8 \to 8 - 1 = 7 \to 4 \times 7 = 28 \to 3 + 28 = 31$.

---

## Proof of Correctness & Linear Time

1. **Stack Monotonicity Invariant:**
   Within any contiguous block above the most recent `'('`, operator precedences on the stack are non-decreasing from bottom to top, and consecutive equal-precedence operators can occur **only** if they are right-associative (`^`).
2. **AST Post-Order Equivalence (Structural Induction):**
   - *Base / Operands:* Numbers and identifiers preserve their exact left-to-right relative order.
   - *Parentheses:* Pushing `'('` freezes the stack beneath it until `')'` pops every operator inside `( ... )`. By induction, the sub-expression emits a complete, self-contained postfix sub-tree before any enclosing operator is emitted.
   - *Precedence & Associativity:* An operator `op1` stays stacked while higher-precedence operators (and, for left-associative `op1`, subsequent equal-precedence operators) execute and emit their right sub-trees. `op1` is emitted only when a lower-or-equal precedence left-associative operator, `')'`, or `EOF` arrives — i.e., immediately after both its left and right sub-trees. This is precisely the post-order traversal of the expression's Abstract Syntax Tree (AST).
3. **Parenthesis Soundness:**
   Every unmatched `')'` empties the stack without finding `'('`, and every unmatched `'('` remains on the stack at `EOF`, so both errors are caught deterministically.
4. **Linear Time ($O(n)$):**
   Tokenization scans each of the $n$ characters once in $O(n)$ time. Each token is pushed onto the operator stack at most once and popped at most once, bounding stack operations by $2k \le 2n$.

---

## Complexity

| Metric | Bound | Notes |
| :--- | :--- | :--- |
| **Time Complexity** | $O(n)$ | Single character scan + at most 1 push and 1 pop per token |
| **Space Complexity** | $O(n)$ | Output RPN vector and operator stack hold at most $O(n)$ tokens |

---

## Usage Guidance

**C++23 ([`shunting_yard.hpp`](shunting_yard.hpp)):**
```cpp
#include "algorithms/strings/shunting_yard/shunting_yard.hpp"

auto rpn = algo::strings::infix_to_postfix("3 + 4 * (2 ^ 3 - 1)");
// rpn == {"3", "4", "2", "3", "^", "1", "-", "*", "+"}
double val = algo::strings::evaluate_postfix(rpn); // 31.0
```

**Python 3 ([`shunting_yard.py`](shunting_yard.py)):**
```python
from shunting_yard import evaluate_postfix, infix_to_postfix

rpn = infix_to_postfix("3 + 4 * (2 ^ 3 - 1)")
val = evaluate_postfix(rpn)  # 31.0
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R ShuntingYard --output-on-failure
python -m unittest discover -s algorithms/strings/shunting_yard
```

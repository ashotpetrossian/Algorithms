# Interactive Pathfinding Visualizer (A\* & Dijkstra)

A zero-dependency dark-mode desktop visualizer built with Python 3 and Tkinter for watching **A\* (Manhattan)** and **Dijkstra (h = 0)** explore obstacle grids step by step, walk a robot along the shortest route, and compare live metrics on the exact same map.

---

## Quick Launch

From the repository root (no `pip install` needed — uses Python's built-in `tkinter`):

```bash
python pathfinding_visualizer/main.py
```

---

## What to Expect & How to Use It

The window opens centered, DPI-scaled to your display, and pre-loaded with the **Classic Wall Gap** maze, Start (`S`), Goal (`G`), and the robot ready to run immediately:

1. **Choose an Algorithm:** Click **`A* (Manhattan)`** (`1`) or **`Dijkstra (h = 0)`** (`2`).
2. **Run, Pause, or Single-Step (works during both Search and Robot Walk):**
   - Press **`▶ Run`** (`Space`) to watch the priority queue expand cells live (amber = open frontier, indigo = expanded, sky blue = active cell), followed by the **robot walking tile-by-tile** along the optimal green path. Press **`⏸ Pause`** (`Space`) anytime to pause either the search or the robot walk.
   - Press **`⏭ Step`** (`Right Arrow`) to advance one node expansion (or one robot tile step) at a time and inspect the live narration bar.
   - Drag the **Step Delay** slider from `120 ms` (slow teaching pace) down to `0 ms` (**Instant**).
3. **Compare A\* vs Dijkstra on the Same Maze:**
   - After running A\*, its stats (`Expanded Nodes`, `Peak Frontier`, `Path Cost`, `CPU Time`) are saved in the **Same-Map Comparison** card.
   - Click **`Dijkstra (h = 0)`** (or press **`↺ Reset Run`** / `R`) and press **`▶ Run`** — the walls stay intact, and the comparison card automatically computes the exact percentage of nodes A\* saved!
4. **Customize the Grid Anytime:**
   - Pick a built-in map (**Classic Wall Gap**, **U-Trap Detour**, **Multi-Room Chicane**, **Open Field**), generate a guaranteed-solvable **Random** maze, or **Clear** all walls.
   - Select **Wall**, **Erase**, **Start S**, or **Goal G** and **left-click / drag** directly on the grid (**right-click / drag** always erases walls).
   - **Hover over any tile** to inspect live `(row, col)`, `state`, `g`, `h`, `f = g + h`, and `parent` — or enable **`Show f (A*) / g (Dijkstra)`** to display priority scores directly on searched tiles.

---

## Architecture & Unit Tests

| File | Responsibility |
| :--- | :--- |
| [`main.py`](main.py) | Entry point with friendly Tkinter check (works from repo root or inside `pathfinding_visualizer/`) |
| [`app.py`](app.py) | DPI-aware dark-slate Tkinter GUI, jitter-free locked layout, full state machine, drag painting, robot walk animation, and live comparison card |
| [`solvers.py`](solvers.py) | Pure generator-based `GridStepSolver` (A\* & Dijkstra with lazy deletion) + pure-CPU `benchmark_solver` |
| [`presets.py`](presets.py) | Curated obstacle maps + guaranteed-solvable random maze generator |
| [`test_solvers.py`](test_solvers.py) | Unit tests for optimal cost parity, edge cases (`start == goal`, blocked endpoints, invalid inputs), and zero duplicate expansions |
| [`test_app_gui.py`](test_app_gui.py) | Automated Tkinter GUI regression tests verifying zero window/canvas jitter on hover, focus-safe keyboard shortcuts, and robot-walk state transitions |

Run all visualizer tests:
```bash
python -m unittest discover -s pathfinding_visualizer -v
```

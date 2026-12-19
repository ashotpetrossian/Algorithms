"""Launch the interactive A* and Dijkstra Pathfinding Visualizer desktop window."""

from __future__ import annotations

import pathlib
import sys

# Allow launching via `python pathfinding_visualizer/main.py` from any working directory.
_THIS_DIR = pathlib.Path(__file__).resolve().parent
if str(_THIS_DIR) not in sys.path:
    sys.path.insert(0, str(_THIS_DIR))

try:
    from app import run_app
except ModuleNotFoundError as exc:
    if exc.name in ("tkinter", "_tkinter"):
        sys.stderr.write(
            "Error: Python's built-in 'tkinter' module is not installed in this Python distribution.\n"
            "Install Tk support (e.g., python3-tk on Linux or official python.org installer on Windows/macOS).\n"
        )
        raise SystemExit(1) from exc
    raise

if __name__ == "__main__":
    run_app()

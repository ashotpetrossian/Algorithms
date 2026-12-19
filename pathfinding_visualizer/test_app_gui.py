"""Automated Tkinter GUI regression tests for PathfindingVisualizerApp."""

from __future__ import annotations

import pathlib
import sys
from types import SimpleNamespace
import unittest

_THIS_DIR = pathlib.Path(__file__).resolve().parent
if str(_THIS_DIR) not in sys.path:
    sys.path.insert(0, str(_THIS_DIR))

try:
    import tkinter as tk
    from app import DEFAULT_HOVER_HINT, PathfindingVisualizerApp
except ImportError:
    tk = None  # type: ignore[assignment]
    DEFAULT_HOVER_HINT = ""
    PathfindingVisualizerApp = None  # type: ignore[assignment,misc]


def _can_create_tk() -> bool:
    if tk is None or PathfindingVisualizerApp is None:
        return False
    try:
        r = tk.Tk()
        r.withdraw()
        r.destroy()
        return True
    except tk.TclError:
        return False


@unittest.skipUnless(_can_create_tk(), "Tkinter or graphical display unavailable")
class TestPathfindingVisualizerGUI(unittest.TestCase):
    def setUp(self) -> None:
        assert tk is not None and PathfindingVisualizerApp is not None
        self.root = tk.Tk()
        try:
            self.root.attributes("-alpha", 0.0)
        except tk.TclError:
            pass
        self.app = PathfindingVisualizerApp(self.root)
        self.root.update_idletasks()
        self.root.update()

    def tearDown(self) -> None:
        self.app._cancel_timers()
        try:
            self.root.destroy()
        except Exception:
            pass

    def _geom(self) -> tuple[int, int, int, int, int, int]:
        self.root.update_idletasks()
        self.root.update()
        return (
            self.root.winfo_width(),
            self.root.winfo_height(),
            self.root.winfo_x(),
            self.root.winfo_y(),
            self.app.canvas.winfo_rootx(),
            self.app.canvas.winfo_rooty(),
        )

    def test_zero_window_and_canvas_jitter_on_hover_presets_and_runs(self) -> None:
        """Regression: moving mouse over canvas or running algorithms must NEVER resize/shift the window."""
        g0 = self._geom()
        cs = self.app.cell_size

        for r, c in ((1, 13), (3, 3), (3, 24), (10, 5), (0, 0)):
            self.app._on_mouse_move(SimpleNamespace(x=1 + c * cs + 5, y=1 + r * cs + 5))
            self.assertEqual(self._geom(), g0, f"Geometry shifted hovering ({r}, {c})")

        self.app._on_mouse_leave(SimpleNamespace())
        self.assertEqual(self._geom(), g0, "Geometry shifted on mouse leave")

        self.app.speed_var.set(0)
        self.app.walk_robot_var.set(False)
        self.app.toggle_run()
        self.assertEqual(self._geom(), g0, "Geometry shifted after A* run")

        self.app._on_mouse_move(SimpleNamespace(x=1 + 3 * cs + 5, y=1 + 3 * cs + 5))
        self.assertEqual(self._geom(), g0, "Geometry shifted hovering searched START cell")

        self.app._select_algorithm("dijkstra")
        self.app.toggle_run()
        self.assertEqual(self._geom(), g0, "Geometry shifted after Dijkstra run")

        self.app.preset_var.set("Open Field")
        self.app._on_preset_selected(SimpleNamespace())
        self.assertEqual(self._geom(), g0, "Geometry shifted switching to Open Field")

        self.app._on_clear_walls()
        self.assertEqual(self._geom(), g0, "Geometry shifted clearing walls")

    def test_drag_paint_works_immediately_after_focusing_another_widget(self) -> None:
        """Regression: transferring focus from a button/slider to canvas must NOT cancel the drag."""
        cs = self.app.cell_size
        self.app.run_btn.focus_force()
        self.root.update()

        # Press on empty cell (0, 0), flush FocusOut from run_btn, then drag to (0, 1).
        self.app._on_left_press(SimpleNamespace(x=1 + 0 * cs + 5, y=1 + 0 * cs + 5))
        self.root.update()
        self.assertEqual(self.app.active_mouse_btn, 1)
        self.assertEqual(self.app.grid[0][0], 1)

        self.app._on_left_drag(SimpleNamespace(x=1 + 1 * cs + 5, y=1 + 0 * cs + 5))
        self.assertEqual(self.app.grid[0][1], 1)

        # Dragging past canvas border refreshes hover_lbl back to default hint cleanly.
        self.app._on_left_drag(SimpleNamespace(x=-20, y=-20))
        self.assertEqual(self.app.hover_lbl.cget("text"), DEFAULT_HOVER_HINT)
        self.app._on_left_release(SimpleNamespace())
        self.assertIsNone(self.app.active_mouse_btn)

    def test_keyboard_shortcuts_do_not_conflict_with_focused_widgets(self) -> None:
        """Regression: Space on Button/Checkbutton and Right on Scale must not trigger global shortcuts."""
        self.app.speed_var.set(50)
        self.assertEqual(self.app.phase, "ready")

        res = self.app._on_key_space(SimpleNamespace(widget=self.app.run_btn))
        self.assertIsNone(res)
        self.assertEqual(self.app.phase, "ready")

        res2 = self.app._on_key_space(SimpleNamespace(widget=self.app.canvas))
        self.assertEqual(res2, "break")
        self.assertEqual(self.app.phase, "searching")
        self.app.toggle_run()
        self.assertEqual(self.app.phase, "paused")

        step_before = self.app.metric_vars["step"].get()
        res3 = self.app._on_key_right(SimpleNamespace(widget=self.app.speed_slider))
        self.assertIsNone(res3)
        self.assertEqual(self.app.metric_vars["step"].get(), step_before)

    def test_robot_walk_state_machine_pause_resume_step_and_toggle(self) -> None:
        """Regression: Pause, Resume, Step, and Animate toggle work cleanly during robot walk."""
        self.app.speed_var.set(0)
        self.app.walk_robot_var.set(True)
        self.app.toggle_run()

        self.assertEqual(self.app.phase, "walking")
        self.assertEqual(self.app.run_btn.cget("text"), "⏸ Pause")

        # Pause -> walk_paused
        self.app.toggle_run()
        self.assertEqual(self.app.phase, "walk_paused")
        self.assertEqual(self.app.run_btn.cget("text"), "▶ Resume")
        idx_before = self.app.walk_index

        # Step advances 1 robot tile without restarting search
        self.app.step_once()
        self.assertEqual(self.app.phase, "walk_paused")
        self.assertEqual(self.app.walk_index, idx_before + 1)

        # Resume -> walking again
        self.app.toggle_run()
        self.assertEqual(self.app.phase, "walking")
        self.assertEqual(self.app.run_btn.cget("text"), "⏸ Pause")

        # Unchecking "Animate robot walk" mid-walk snaps immediately to Goal & updates narration
        self.app.walk_robot_var.set(False)
        self.app._on_walk_toggle()
        self.assertEqual(self.app.phase, "finished")
        self.assertEqual(self.app.robot_pos, self.app.goal)
        self.assertIn("Robot arrived at Goal", self.app.narration_lbl.cget("text"))

    def test_hover_bar_refreshes_after_reset_and_wall_edits(self) -> None:
        cs = self.app.cell_size
        self.app.speed_var.set(0)
        self.app.walk_robot_var.set(False)
        self.app.toggle_run()

        self.app._on_mouse_move(SimpleNamespace(x=1 + 3 * cs + 5, y=1 + 3 * cs + 5))
        self.assertIn("state=path", self.app.hover_lbl.cget("text"))

        self.app.reset_run()
        self.assertIn("unvisited", self.app.hover_lbl.cget("text"))

        self.app._on_mouse_leave(SimpleNamespace())
        self.assertEqual(self.app.hover_lbl.cget("text"), DEFAULT_HOVER_HINT)

    def test_reclicking_same_algorithm_preserves_progress(self) -> None:
        self.app.step_once()
        self.assertEqual(self.app.phase, "paused")
        self.assertEqual(self.app.metric_vars["step"].get(), "1")

        self.app._on_algorithm_changed()
        self.assertEqual(self.app.phase, "paused")
        self.assertEqual(self.app.metric_vars["step"].get(), "1")


if __name__ == "__main__":
    unittest.main()

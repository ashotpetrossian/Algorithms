"""Modern dark-slate Tkinter interactive visualizer for A* and Dijkstra grid pathfinding."""

from __future__ import annotations

import ctypes
import sys
import tkinter as tk
from tkinter import ttk
from typing import Literal, Optional

from presets import DEFAULT_COLS, DEFAULT_ROWS, PRESET_BUILDERS, GridPreset, generate_random_preset
from solvers import GridStepSolver, Pos, SolverSummary, StepEvent, benchmark_solver

# Dark-slate palette matching the repository's SVG visualizers
BG_APP = "#0b1120"
BG_CARD = "#0f172a"
BG_SURFACE = "#172033"
BORDER = "#334155"
FG_PRIMARY = "#f8fafc"
FG_SECONDARY = "#cbd5e1"
FG_MUTED = "#94a3b8"

CELL_EMPTY = "#131c2e"
CELL_GRIDLINE = "#1e293b"
CELL_WALL = "#7f1d1d"
CELL_WALL_BORDER = "#dc2626"
CELL_START = "#15803d"
CELL_GOAL = "#0369a1"
CELL_OPEN = "#92400e"
CELL_EXPANDED = "#3730a3"
CELL_ACTIVE = "#0369a1"  # > 6:1 contrast against #f8fafc
CELL_PATH = "#166534"

ACCENT_CYAN = "#38bdf8"
ACCENT_GREEN = "#22c55e"
ACCENT_AMBER = "#f59e0b"
ACCENT_RED = "#ef4444"
ACCENT_PURPLE = "#a855f7"

DEFAULT_HOVER_HINT = "Hover any cell for (r, c), g, h, f  |  Left-drag: brush  |  Right-drag: erase wall"
SPACE_NATIVE_WIDGETS = frozenset(
    {"Button", "TButton", "Checkbutton", "TCheckbutton", "Radiobutton", "TRadiobutton", "Scale", "TScale", "TCombobox", "Entry", "TEntry", "Text"}
)
ARROW_NATIVE_WIDGETS = frozenset({"Scale", "TScale", "TCombobox", "Entry", "TEntry", "Text"})
TEXT_INPUT_WIDGETS = frozenset({"Entry", "TEntry", "Text", "TCombobox"})

Phase = Literal["ready", "searching", "paused", "walking", "walk_paused", "finished"]


def _enable_hidpi() -> None:
    if sys.platform == "win32":
        try:
            ctypes.windll.shcore.SetProcessDpiAwareness(1)
        except Exception:
            try:
                ctypes.windll.user32.SetProcessDPIAware()
            except Exception:
                pass


class PathfindingVisualizerApp:
    """Interactive desktop app to visualize and compare A* and Dijkstra on customizable grids."""

    def __init__(self, root: tk.Tk) -> None:
        self.root = root
        self.root.title("Pathfinding Visualizer — A* & Dijkstra")
        self.root.configure(bg=BG_APP)

        self.rows = DEFAULT_ROWS
        self.cols = DEFAULT_COLS
        self.grid: list[list[int]] = [[0] * self.cols for _ in range(self.rows)]
        self.start: Pos = (3, 3)
        self.goal: Pos = (3, 24)

        # Compute DPI-aware sidebar width and tile size so the window fits cleanly on any display.
        self.dpi_scale = max(1.0, float(self.root.winfo_fpixels("1i")) / 96.0)
        screen_w = self.root.winfo_screenwidth()
        screen_h = self.root.winfo_screenheight()
        self.sidebar_width = int(round(350 * self.dpi_scale))
        avail_w = max(560, int(screen_w * 0.90) - self.sidebar_width - int(96 * self.dpi_scale))
        avail_h = max(360, int(screen_h * 0.86) - int(220 * self.dpi_scale))
        self.cell_size = max(18, min(34, avail_w // self.cols, avail_h // self.rows))

        # Runtime state & explicit playback state machine
        self.algo_var = tk.StringVar(value="astar")
        self._last_algo = "astar"
        self.tool_var = tk.StringVar(value="wall")
        self.preset_var = tk.StringVar(value="Classic Wall Gap")
        self.speed_var = tk.IntVar(value=18)  # ms per search step (0 = instant)
        self.show_scores_var = tk.BooleanVar(value=False)
        self.walk_robot_var = tk.BooleanVar(value=True)

        self.phase: Phase = "ready"
        self.solver: Optional[GridStepSolver] = None
        self.step_gen = None
        self.active_cell: Optional[Pos] = None
        self.after_id: Optional[str] = None
        self.walk_after_id: Optional[str] = None
        self.active_mouse_btn: Optional[int] = None
        self.drag_paint_value: Optional[int] = None
        self.hover_cell: Optional[Pos] = None

        # Side-by-side comparison metrics for the current grid layout
        self.comparison: dict[str, Optional[SolverSummary]] = {"astar": None, "dijkstra": None}

        # Canvas item caches
        self.cell_rects: list[list[int]] = [[0] * self.cols for _ in range(self.rows)]
        self.cell_texts: list[list[int]] = [[0] * self.cols for _ in range(self.rows)]
        self.corner_badges: list[int] = []
        self.trail_line_id: Optional[int] = None
        self.robot_items: list[int] = []
        self.robot_pos: Pos = self.start
        self.walk_path: tuple[Pos, ...] = ()
        self.walk_index = 0

        self._configure_ttk_styles()
        self._build_layout()
        self._bind_shortcuts()
        self.load_preset(PRESET_BUILDERS["Classic Wall Gap"]())
        self._finalize_initial_geometry()

    def _configure_ttk_styles(self) -> None:
        style = ttk.Style(self.root)
        try:
            style.theme_use("clam")
        except tk.TclError:
            pass
        style.configure(
            "Dark.TCombobox",
            fieldbackground=BG_SURFACE,
            background=BG_SURFACE,
            foreground=FG_PRIMARY,
            bordercolor=BORDER,
            arrowcolor=ACCENT_CYAN,
        )
        style.map(
            "Dark.TCombobox",
            fieldbackground=[("readonly", BG_SURFACE)],
            foreground=[("readonly", FG_PRIMARY)],
            selectbackground=[("readonly", BG_SURFACE)],
            selectforeground=[("readonly", FG_PRIMARY)],
        )
        self.root.option_add("*TCombobox*Listbox.background", BG_SURFACE)
        self.root.option_add("*TCombobox*Listbox.foreground", FG_PRIMARY)
        self.root.option_add("*TCombobox*Listbox.selectBackground", "#0c4a6e")
        self.root.option_add("*TCombobox*Listbox.selectForeground", FG_PRIMARY)

    def _finalize_initial_geometry(self) -> None:
        """Lock initial window size and center it on screen so hover/text updates never shift it."""
        self.root.update_idletasks()
        sw = self.root.winfo_screenwidth()
        sh = self.root.winfo_screenheight()
        req_w = self.root.winfo_reqwidth()
        req_h = self.root.winfo_reqheight()
        win_w = min(req_w, max(640, sw - 40))
        win_h = min(req_h, max(480, sh - 70))
        pos_x = max(0, (sw - win_w) // 2)
        pos_y = max(0, (sh - win_h) // 2)
        self.root.geometry(f"{win_w}x{win_h}+{pos_x}+{pos_y}")
        self.root.minsize(win_w, win_h)

    def _build_layout(self) -> None:
        outer = tk.Frame(self.root, bg=BG_APP, padx=14, pady=12)
        outer.pack(fill="both", expand=True)
        outer.grid_columnconfigure(0, weight=1)
        outer.grid_columnconfigure(1, weight=0)
        outer.grid_rowconfigure(1, weight=1)

        # --- Top Header Bar ---
        hdr = tk.Frame(outer, bg=BG_CARD, highlightbackground=BORDER, highlightthickness=1, padx=14, pady=9)
        hdr.grid(row=0, column=0, columnspan=2, sticky="ew", pady=(0, 10))
        hdr.grid_columnconfigure(0, weight=1)

        tk.Label(
            hdr,
            text="Pathfinding Visualizer — A* vs Dijkstra",
            font=("Segoe UI", 14, "bold"),
            bg=BG_CARD,
            fg=FG_PRIMARY,
            anchor="w",
        ).grid(row=0, column=0, sticky="w")

        # width=1 prevents dynamic subtitle text from ever pushing window width wider.
        self.subtitle_lbl = tk.Label(
            hdr,
            text="Draw walls, pick an algorithm, run step-by-step, and compare live metrics on the exact same maze.",
            font=("Segoe UI", 10),
            bg=BG_CARD,
            fg=FG_MUTED,
            anchor="w",
            width=1,
        )
        self.subtitle_lbl.grid(row=1, column=0, sticky="ew", pady=(2, 0))

        self.status_badge = tk.Label(
            hdr,
            text="READY",
            font=("Consolas", 10, "bold"),
            bg="#0c4a6e",
            fg=ACCENT_CYAN,
            width=15,
            pady=4,
        )
        self.status_badge.grid(row=0, column=1, rowspan=2, sticky="e", padx=(12, 0))

        # --- Left Column: Legend + Grid Canvas + Narration/Hover Bar ---
        left = tk.Frame(outer, bg=BG_CARD, highlightbackground=BORDER, highlightthickness=1, padx=12, pady=10)
        left.grid(row=1, column=0, sticky="nsew", padx=(0, 12))
        left.grid_rowconfigure(1, weight=1)
        left.grid_columnconfigure(0, weight=1)

        # Color Legend Strip
        legend = tk.Frame(left, bg=BG_CARD)
        legend.grid(row=0, column=0, sticky="ew", pady=(0, 8))
        swatch_sz = max(12, int(round(12 * self.dpi_scale)))
        legend_items = [
            ("Start (S)", CELL_START, ACCENT_GREEN),
            ("Goal (G)", CELL_GOAL, ACCENT_CYAN),
            ("Wall", CELL_WALL, CELL_WALL_BORDER),
            ("Open Frontier", CELL_OPEN, ACCENT_AMBER),
            ("Expanded", CELL_EXPANDED, "#818cf8"),
            ("Active", CELL_ACTIVE, ACCENT_CYAN),
            ("Shortest Path", CELL_PATH, ACCENT_GREEN),
        ]
        for label_txt, fill_c, border_c in legend_items:
            item = tk.Frame(legend, bg=BG_CARD)
            item.pack(side="left", padx=(0, 10))
            swatch = tk.Canvas(item, width=swatch_sz, height=swatch_sz, bg=BG_CARD, highlightthickness=0)
            swatch.create_rectangle(1, 1, swatch_sz - 1, swatch_sz - 1, fill=fill_c, outline=border_c, width=1.5)
            swatch.pack(side="left", padx=(0, 5))
            tk.Label(item, text=label_txt, font=("Segoe UI", 9), bg=BG_CARD, fg=FG_SECONDARY).pack(side="left")

        # Main Grid Canvas
        canvas_w = self.cols * self.cell_size + 2
        canvas_h = self.rows * self.cell_size + 2
        canvas_holder = tk.Frame(left, bg=BG_APP, padx=2, pady=2)
        canvas_holder.grid(row=1, column=0, sticky="n")

        self.canvas = tk.Canvas(
            canvas_holder,
            width=canvas_w,
            height=canvas_h,
            bg=BG_APP,
            highlightthickness=0,
            cursor="crosshair",
        )
        self.canvas.pack()

        score_font_pt = max(7, min(9, int(round(self.cell_size / (4.2 * self.dpi_scale)))))
        for r in range(self.rows):
            for c in range(self.cols):
                x1 = 1 + c * self.cell_size
                y1 = 1 + r * self.cell_size
                x2 = x1 + self.cell_size
                y2 = y1 + self.cell_size
                rect = self.canvas.create_rectangle(
                    x1, y1, x2, y2, fill=CELL_EMPTY, outline=CELL_GRIDLINE, width=1, tags=("cell_rect",)
                )
                txt = self.canvas.create_text(
                    (x1 + x2) / 2,
                    (y1 + y2) / 2,
                    text="",
                    font=("Consolas", score_font_pt, "bold"),
                    fill=FG_PRIMARY,
                    tags=("cell_text",),
                )
                self.cell_rects[r][c] = rect
                self.cell_texts[r][c] = txt

        self.canvas.bind("<Button-1>", self._on_left_press)
        self.canvas.bind("<B1-Motion>", self._on_left_drag)
        self.canvas.bind("<ButtonRelease-1>", self._on_left_release)
        self.canvas.bind("<Button-3>", self._on_right_press)
        self.canvas.bind("<B3-Motion>", self._on_right_drag)
        self.canvas.bind("<ButtonRelease-3>", self._on_right_release)
        self.canvas.bind("<Motion>", self._on_mouse_move)
        self.canvas.bind("<Leave>", self._on_mouse_leave)
        self.canvas.bind("<FocusOut>", self._on_focus_out)

        # Hover Inspector & Live Step Narration Bar (width=1 guarantees zero window-width propagation)
        info_bar = tk.Frame(left, bg=BG_SURFACE, highlightbackground=BORDER, highlightthickness=1, padx=10, pady=7)
        info_bar.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        info_bar.grid_columnconfigure(0, weight=1)

        self.narration_lbl = tk.Label(
            info_bar,
            text="Ready — press Run (Space) or Step (Right Arrow) to begin.",
            font=("Consolas", 10, "bold"),
            bg=BG_SURFACE,
            fg=ACCENT_CYAN,
            anchor="w",
            width=1,
        )
        self.narration_lbl.grid(row=0, column=0, sticky="ew")

        self.hover_lbl = tk.Label(
            info_bar,
            text=DEFAULT_HOVER_HINT,
            font=("Consolas", 9),
            bg=BG_SURFACE,
            fg=FG_MUTED,
            anchor="w",
            width=1,
        )
        self.hover_lbl.grid(row=1, column=0, sticky="ew", pady=(3, 0))

        # --- Right Column: Grid-managed cards with locked DPI-scaled width ---
        right = tk.Frame(outer, bg=BG_APP)
        right.grid(row=1, column=1, sticky="ns")
        right.grid_columnconfigure(0, minsize=self.sidebar_width, weight=1)

        self._build_algorithm_card(right, row=0)
        self._build_map_tools_card(right, row=1)
        self._build_metrics_card(right, row=2)
        self._build_comparison_card(right, row=3)

    def _card(self, parent: tk.Widget, title: str, row: int) -> tk.Frame:
        frame = tk.Frame(parent, bg=BG_CARD, highlightbackground=BORDER, highlightthickness=1, padx=11, pady=8)
        frame.grid(row=row, column=0, sticky="ew", pady=(0, 8))
        tk.Label(
            frame,
            text=title.upper(),
            font=("Segoe UI", 9, "bold"),
            bg=BG_CARD,
            fg=FG_MUTED,
            anchor="w",
        ).pack(fill="x", pady=(0, 6))
        return frame

    def _build_algorithm_card(self, parent: tk.Widget, row: int) -> None:
        card = self._card(parent, "1. Algorithm & Playback", row=row)

        algo_row = tk.Frame(card, bg=BG_CARD)
        algo_row.pack(fill="x", pady=(0, 8))
        for val, label in (("astar", "A* (Manhattan)"), ("dijkstra", "Dijkstra (h = 0)")):
            rb = tk.Radiobutton(
                algo_row,
                text=label,
                variable=self.algo_var,
                value=val,
                command=self._on_algorithm_changed,
                indicatoron=False,
                font=("Segoe UI", 10, "bold"),
                bg=BG_SURFACE,
                fg=FG_SECONDARY,
                selectcolor="#0c4a6e",
                activebackground="#1e3a5f",
                activeforeground=FG_PRIMARY,
                bd=1,
                relief="solid",
                pady=5,
                cursor="hand2",
            )
            rb.pack(side="left", expand=True, fill="x", padx=2)

        btn_row = tk.Frame(card, bg=BG_CARD)
        btn_row.pack(fill="x", pady=(0, 8))
        for col in range(3):
            btn_row.grid_columnconfigure(col, weight=1, uniform="play_btns")

        self.run_btn = tk.Button(
            btn_row,
            text="▶ Run",
            command=self.toggle_run,
            font=("Segoe UI", 10, "bold"),
            bg="#15803d",
            fg=FG_PRIMARY,
            activebackground="#16a34a",
            activeforeground=FG_PRIMARY,
            relief="flat",
            width=10,
            pady=5,
            cursor="hand2",
        )
        self.run_btn.grid(row=0, column=0, sticky="ew", padx=(0, 4))

        self.step_btn = tk.Button(
            btn_row,
            text="⏭ Step",
            command=self.step_once,
            font=("Segoe UI", 10, "bold"),
            bg="#0369a1",
            fg=FG_PRIMARY,
            activebackground="#0284c7",
            activeforeground=FG_PRIMARY,
            relief="flat",
            width=8,
            pady=5,
            cursor="hand2",
        )
        self.step_btn.grid(row=0, column=1, sticky="ew", padx=4)

        self.reset_btn = tk.Button(
            btn_row,
            text="↺ Reset Run",
            command=self.reset_run,
            font=("Segoe UI", 10, "bold"),
            bg=BG_SURFACE,
            fg=FG_PRIMARY,
            activebackground="#334155",
            activeforeground=FG_PRIMARY,
            relief="flat",
            width=10,
            pady=5,
            cursor="hand2",
        )
        self.reset_btn.grid(row=0, column=2, sticky="ew", padx=(4, 0))

        speed_row = tk.Frame(card, bg=BG_CARD)
        speed_row.pack(fill="x", pady=(0, 4))
        tk.Label(speed_row, text="Step Delay:", font=("Segoe UI", 9), bg=BG_CARD, fg=FG_SECONDARY).pack(side="left")
        self.speed_lbl = tk.Label(
            speed_row, text="18 ms", font=("Consolas", 9, "bold"), bg=BG_CARD, fg=ACCENT_CYAN, width=8, anchor="e"
        )
        self.speed_lbl.pack(side="right")

        self.speed_slider = tk.Scale(
            card,
            from_=0,
            to=120,
            orient="horizontal",
            variable=self.speed_var,
            command=self._on_speed_change,
            showvalue=False,
            bg=BG_CARD,
            fg=FG_PRIMARY,
            troughcolor=BG_SURFACE,
            activebackground=ACCENT_CYAN,
            highlightthickness=0,
            bd=0,
        )
        self.speed_slider.pack(fill="x")

        opt_row = tk.Frame(card, bg=BG_CARD)
        opt_row.pack(fill="x", pady=(4, 0))
        tk.Checkbutton(
            opt_row,
            text="Show f (A*) / g (Dijkstra)",
            variable=self.show_scores_var,
            command=self._refresh_all_cell_labels,
            font=("Segoe UI", 9),
            bg=BG_CARD,
            fg=FG_SECONDARY,
            selectcolor=BG_SURFACE,
            activebackground=BG_CARD,
            activeforeground=FG_PRIMARY,
            cursor="hand2",
        ).pack(side="left")
        tk.Checkbutton(
            opt_row,
            text="Animate robot walk",
            variable=self.walk_robot_var,
            command=self._on_walk_toggle,
            font=("Segoe UI", 9),
            bg=BG_CARD,
            fg=FG_SECONDARY,
            selectcolor=BG_SURFACE,
            activebackground=BG_CARD,
            activeforeground=FG_PRIMARY,
            cursor="hand2",
        ).pack(side="right")

    def _build_map_tools_card(self, parent: tk.Widget, row: int) -> None:
        card = self._card(parent, "2. Map Presets & Grid Brush", row=row)

        preset_row = tk.Frame(card, bg=BG_CARD)
        preset_row.pack(fill="x", pady=(0, 6))

        self.preset_combo = ttk.Combobox(
            preset_row,
            textvariable=self.preset_var,
            values=list(PRESET_BUILDERS.keys()),
            state="readonly",
            style="Dark.TCombobox",
            width=18,
        )
        self.preset_combo.pack(side="left", fill="x", expand=True, padx=(0, 6))
        self.preset_combo.bind("<<ComboboxSelected>>", self._on_preset_selected)

        tk.Button(
            preset_row,
            text="Random",
            command=self._on_random_maze,
            font=("Segoe UI", 9, "bold"),
            bg="#4c1d95",
            fg=FG_PRIMARY,
            activebackground="#6d28d9",
            activeforeground=FG_PRIMARY,
            relief="flat",
            padx=9,
            pady=4,
            cursor="hand2",
        ).pack(side="left", padx=(0, 4))

        tk.Button(
            preset_row,
            text="Clear",
            command=self._on_clear_walls,
            font=("Segoe UI", 9, "bold"),
            bg=BG_SURFACE,
            fg=FG_SECONDARY,
            activebackground="#334155",
            activeforeground=FG_PRIMARY,
            relief="flat",
            padx=8,
            pady=4,
            cursor="hand2",
        ).pack(side="left")

        brush_row = tk.Frame(card, bg=BG_CARD)
        brush_row.pack(fill="x")
        for col in range(4):
            brush_row.grid_columnconfigure(col, weight=1, uniform="brushes")

        brushes = [
            ("wall", "Wall"),
            ("erase", "Erase"),
            ("start", "Start S"),
            ("goal", "Goal G"),
        ]
        for idx, (val, text) in enumerate(brushes):
            tk.Radiobutton(
                brush_row,
                text=text,
                variable=self.tool_var,
                value=val,
                indicatoron=False,
                font=("Segoe UI", 9, "bold"),
                bg=BG_SURFACE,
                fg=FG_SECONDARY,
                selectcolor="#1e3a5f",
                activebackground="#334155",
                activeforeground=FG_PRIMARY,
                bd=1,
                relief="solid",
                pady=3,
                cursor="hand2",
            ).grid(row=0, column=idx, sticky="ew", padx=2)

    def _build_metrics_card(self, parent: tk.Widget, row: int) -> None:
        card = self._card(parent, "3. Live Run Metrics", row=row)

        grid = tk.Frame(card, bg=BG_CARD)
        grid.pack(fill="x")
        for col in range(3):
            grid.grid_columnconfigure(col, weight=1, uniform="metric_cols")

        self.metric_vars: dict[str, tk.StringVar] = {}
        specs = [
            ("step", "Step #", ACCENT_CYAN),
            ("expanded", "Expanded", ACCENT_PURPLE),
            ("frontier", "Frontier PQ", ACCENT_AMBER),
            ("peak", "Peak PQ", FG_PRIMARY),
            ("cost", "Path Cost", ACCENT_GREEN),
            ("cpu", "CPU Time", ACCENT_CYAN),
        ]
        for idx, (key, label, color) in enumerate(specs):
            r, c = divmod(idx, 3)
            box = tk.Frame(grid, bg=BG_SURFACE, highlightbackground=BORDER, highlightthickness=1, padx=6, pady=5)
            box.grid(row=r, column=c, sticky="ew", padx=2, pady=2)
            tk.Label(box, text=label, font=("Segoe UI", 8), bg=BG_SURFACE, fg=FG_MUTED).pack()
            var = tk.StringVar(value="—")
            self.metric_vars[key] = var
            tk.Label(box, textvariable=var, font=("Consolas", 11, "bold"), bg=BG_SURFACE, fg=color).pack()

        # width=1 prevents stale_lbl from ever expanding sidebar width.
        self.stale_lbl = tk.Label(
            card,
            text="Stale PQ skipped (lazy deletion): 0",
            font=("Consolas", 9),
            bg=BG_CARD,
            fg=FG_MUTED,
            anchor="w",
            width=1,
        )
        self.stale_lbl.pack(fill="x", pady=(5, 0))

    def _build_comparison_card(self, parent: tk.Widget, row: int) -> None:
        card = self._card(parent, "4. Same-Map Comparison (A* vs Dijkstra)", row=row)

        table = tk.Frame(card, bg=BG_CARD)
        table.pack(fill="x")
        table.grid_columnconfigure(0, weight=2)
        table.grid_columnconfigure(1, weight=1, uniform="comp_vals")
        table.grid_columnconfigure(2, weight=1, uniform="comp_vals")

        headers = ("Metric", "A*", "Dijkstra")
        for col, h in enumerate(headers):
            tk.Label(
                table,
                text=h,
                font=("Consolas", 9, "bold"),
                bg=BG_SURFACE,
                fg=ACCENT_CYAN if col == 1 else (ACCENT_AMBER if col == 2 else FG_MUTED),
                pady=3,
            ).grid(row=0, column=col, sticky="ew", padx=1, pady=(0, 2))

        self.comp_vars: dict[tuple[str, str], tk.StringVar] = {}
        rows = [
            ("expanded", "Expanded Nodes"),
            ("peak", "Peak Frontier"),
            ("cost", "Path Cost"),
            ("cpu", "CPU Time (ms)"),
        ]
        for r_idx, (mkey, mlabel) in enumerate(rows, start=1):
            tk.Label(
                table, text=mlabel, font=("Segoe UI", 9), bg=BG_CARD, fg=FG_SECONDARY, anchor="w", padx=4
            ).grid(row=r_idx, column=0, sticky="ew", pady=1)
            for c_idx, akey in enumerate(("astar", "dijkstra"), start=1):
                var = tk.StringVar(value="—")
                self.comp_vars[(mkey, akey)] = var
                tk.Label(
                    table, textvariable=var, font=("Consolas", 9, "bold"), bg=BG_CARD, fg=FG_PRIMARY
                ).grid(row=r_idx, column=c_idx, sticky="ew", pady=1)

        # Fixed height=3 + DPI-scaled wraplength prevents vertical bouncing when summary text updates.
        summary_wrap = max(240, self.sidebar_width - int(44 * self.dpi_scale))
        self.comp_summary_lbl = tk.Label(
            card,
            text="Run A*, then click Dijkstra (h = 0) and press Run to compare on this map!",
            font=("Segoe UI", 9),
            bg=BG_SURFACE,
            fg=FG_MUTED,
            wraplength=summary_wrap,
            justify="left",
            anchor="w",
            width=1,
            height=3,
            padx=8,
            pady=4,
        )
        self.comp_summary_lbl.pack(fill="x", pady=(6, 0))

    # --- Focus-Safe Keyboard Shortcuts ---

    def _bind_shortcuts(self) -> None:
        self.root.bind("<space>", self._on_key_space)
        self.root.bind("<Right>", self._on_key_right)
        self.root.bind("r", self._on_key_reset)
        self.root.bind("R", self._on_key_reset)
        self.root.bind("1", lambda e: self._on_key_algo(e, "astar"))
        self.root.bind("2", lambda e: self._on_key_algo(e, "dijkstra"))
        self.root.protocol("WM_DELETE_WINDOW", self._on_close)

    def _widget_class(self, event: tk.Event) -> str:  # type: ignore[type-arg]
        widget = getattr(event, "widget", None)
        return widget.winfo_class() if widget is not None else ""

    def _on_key_space(self, event: tk.Event) -> Optional[str]:  # type: ignore[type-arg]
        if self._widget_class(event) in SPACE_NATIVE_WIDGETS:
            return None
        self.toggle_run()
        return "break"

    def _on_key_right(self, event: tk.Event) -> Optional[str]:  # type: ignore[type-arg]
        if self._widget_class(event) in ARROW_NATIVE_WIDGETS:
            return None
        self.step_once()
        return "break"

    def _on_key_reset(self, event: tk.Event) -> Optional[str]:  # type: ignore[type-arg]
        if self._widget_class(event) in TEXT_INPUT_WIDGETS:
            return None
        self.reset_run()
        return "break"

    def _on_key_algo(self, event: tk.Event, algo: str) -> Optional[str]:  # type: ignore[type-arg]
        if self._widget_class(event) in TEXT_INPUT_WIDGETS:
            return None
        self._select_algorithm(algo)
        return "break"

    def _select_algorithm(self, algo: str) -> None:
        if self.algo_var.get() != algo or self._last_algo != algo:
            self.algo_var.set(algo)
            self._on_algorithm_changed()

    def _on_close(self) -> None:
        self._cancel_timers()
        self.root.destroy()

    def _cancel_timers(self) -> None:
        if self.after_id is not None:
            try:
                self.root.after_cancel(self.after_id)
            except tk.TclError:
                pass
            self.after_id = None
        if self.walk_after_id is not None:
            try:
                self.root.after_cancel(self.walk_after_id)
            except tk.TclError:
                pass
            self.walk_after_id = None

    def _set_status(self, text: str, bg: str, fg: str) -> None:
        self.status_badge.config(text=text, bg=bg, fg=fg)

    # --- Map Loading & Grid Painting ---

    def load_preset(self, preset: GridPreset) -> None:
        if preset.rows != self.rows or preset.cols != self.cols:
            raise ValueError(f"preset dimensions ({preset.rows}x{preset.cols}) do not match grid ({self.rows}x{self.cols})")
        self.grid = preset.to_grid()
        self.start = preset.start
        self.goal = preset.goal
        self.preset_var.set(preset.name)
        self.subtitle_lbl.config(text=f"{preset.name} — {preset.description}")
        self._clear_comparison()
        self.reset_run()

    def _on_preset_selected(self, _event: tk.Event) -> None:  # type: ignore[type-arg]
        builder = PRESET_BUILDERS.get(self.preset_var.get())
        if builder:
            self.load_preset(builder())
        self.canvas.focus_set()

    def _on_random_maze(self) -> None:
        preset = generate_random_preset()
        self.load_preset(preset)

    def _on_clear_walls(self) -> None:
        self.grid = [[0] * self.cols for _ in range(self.rows)]
        self.preset_var.set("Custom Grid")
        self.subtitle_lbl.config(text="Custom Grid — All walls cleared. Left-drag to draw obstacles, then press Run.")
        self._clear_comparison()
        self.reset_run()
        self.narration_lbl.config(text="All walls cleared — draw new obstacles or press Run.")

    def _clear_comparison(self) -> None:
        self.comparison = {"astar": None, "dijkstra": None}
        for var in self.comp_vars.values():
            var.set("—")
        self.comp_summary_lbl.config(
            text="Run A*, then click Dijkstra (h = 0) and press Run to compare on this map!",
            bg=BG_SURFACE,
            fg=FG_MUTED,
        )

    def _update_comparison_display(self) -> None:
        for akey in ("astar", "dijkstra"):
            s = self.comparison[akey]
            if s is None:
                for mkey in ("expanded", "peak", "cost", "cpu"):
                    self.comp_vars[(mkey, akey)].set("—")
            else:
                self.comp_vars[("expanded", akey)].set(str(s.expanded_nodes))
                self.comp_vars[("peak", akey)].set(str(s.peak_frontier))
                self.comp_vars[("cost", akey)].set(str(s.path_cost) if s.found else "None")
                self.comp_vars[("cpu", akey)].set(f"{s.compute_ms:.2f}")

        sa = self.comparison["astar"]
        sd = self.comparison["dijkstra"]
        if sa is not None and sd is not None:
            if sa.found and sd.found and sd.expanded_nodes > 0:
                saved = (1.0 - sa.expanded_nodes / sd.expanded_nodes) * 100.0
                if saved > 0.5:
                    msg = f"Same optimal cost ({sa.path_cost}) — A* expanded {saved:.1f}% fewer nodes than Dijkstra!"
                elif saved < -0.5:
                    msg = f"Same optimal cost ({sa.path_cost}) — Dijkstra expanded {-saved:.1f}% fewer nodes here."
                else:
                    msg = f"Same optimal cost ({sa.path_cost}) and identical expansion count ({sa.expanded_nodes})."
                self.comp_summary_lbl.config(text=msg, bg="#052e16", fg="#86efac")
            else:
                self.comp_summary_lbl.config(
                    text=f"No path found — A* searched {sa.expanded_nodes}, Dijkstra searched {sd.expanded_nodes} cells.",
                    bg="#450a0a",
                    fg="#fca5a5",
                )
        elif sa is not None:
            self.comp_summary_lbl.config(
                text="A* recorded! Now click Dijkstra (h = 0) and press Run to compare on this exact map.",
                bg="#0c4a6e",
                fg="#bae6fd",
            )
        elif sd is not None:
            self.comp_summary_lbl.config(
                text="Dijkstra recorded! Now click A* (Manhattan) and press Run to compare on this exact map.",
                bg="#0c4a6e",
                fg="#bae6fd",
            )

    def _cell_center(self, pos: Pos) -> tuple[float, float]:
        r, c = pos
        return (1 + c * self.cell_size + self.cell_size / 2.0, 1 + r * self.cell_size + self.cell_size / 2.0)

    def _draw_corner_badges(self) -> None:
        """Keep crisp S and G corner indicators visible even while the robot stands on Start or Goal."""
        for item_id in self.corner_badges:
            self.canvas.delete(item_id)
        self.corner_badges.clear()

        badge_pt = max(6, min(8, int(round(self.cell_size / (4.6 * self.dpi_scale)))))
        for pos, ch, color in ((self.start, "S", "#dcfce7"), (self.goal, "G", "#e0f2fe")):
            x1 = 1 + pos[1] * self.cell_size
            y1 = 1 + pos[0] * self.cell_size
            bid = self.canvas.create_text(
                x1 + 4,
                y1 + 3,
                text=ch,
                anchor="nw",
                font=("Consolas", badge_pt, "bold"),
                fill=color,
                tags=("corner_badge",),
            )
            self.corner_badges.append(bid)

    def _draw_robot(self, pos: Pos, celebrating: bool = False) -> None:
        for item_id in self.robot_items:
            self.canvas.delete(item_id)
        self.robot_items.clear()
        self.robot_pos = pos

        cx, cy = self._cell_center(pos)
        s = self.cell_size / 34.0
        visor_color = ACCENT_GREEN if celebrating else ACCENT_CYAN
        chassis_border = ACCENT_GREEN if celebrating else ACCENT_CYAN

        ids = [
            self.canvas.create_line(cx, cy - 9.5 * s, cx, cy - 13.5 * s, fill="#bae6fd", width=max(1.2, 1.8 * s), tags=("robot",)),
            self.canvas.create_oval(cx - 2.2 * s, cy - 15 * s, cx + 2.2 * s, cy - 10.6 * s, fill=visor_color, outline="", tags=("robot",)),
            self.canvas.create_rectangle(cx - 12.5 * s, cy - 4 * s, cx - 9.5 * s, cy + 8 * s, fill="#64748b", outline="", tags=("robot",)),
            self.canvas.create_rectangle(cx + 9.5 * s, cy - 4 * s, cx + 12.5 * s, cy + 8 * s, fill="#64748b", outline="", tags=("robot",)),
            self.canvas.create_rectangle(cx - 9.5 * s, cy - 9.5 * s, cx + 9.5 * s, cy + 9.5 * s, fill="#0f172a", outline=chassis_border, width=max(1.4, 2.0 * s), tags=("robot",)),
            self.canvas.create_rectangle(cx - 7 * s, cy - 6 * s, cx + 7 * s, cy + 1 * s, fill="#082f49", outline="", tags=("robot",)),
            self.canvas.create_oval(cx - 5 * s, cy - 4.2 * s, cx - 1.8 * s, cy - 1 * s, fill=visor_color, outline="", tags=("robot",)),
            self.canvas.create_oval(cx + 1.8 * s, cy - 4.2 * s, cx + 5 * s, cy - 1 * s, fill=visor_color, outline="", tags=("robot",)),
            self.canvas.create_rectangle(cx - 4.2 * s, cy + 3.8 * s, cx + 4.2 * s, cy + 6.2 * s, fill=ACCENT_GREEN, outline="", tags=("robot",)),
        ]
        self.robot_items.extend(ids)
        self._enforce_z_order()

    def _enforce_z_order(self) -> None:
        """Keep z-order consistent: cell_rect < trail < cell_text < robot < corner_badge."""
        if self.trail_line_id is not None:
            self.canvas.tag_raise(self.trail_line_id, "cell_rect")
        self.canvas.tag_raise("cell_text")
        self.canvas.tag_raise("robot")
        self.canvas.tag_raise("corner_badge")

    def _paint_cell(self, pos: Pos, override_fill: Optional[str] = None, override_outline: Optional[str] = None) -> None:
        r, c = pos
        rect = self.cell_rects[r][c]
        txt = self.cell_texts[r][c]

        if override_fill is not None:
            fill = override_fill
            outline = override_outline or CELL_GRIDLINE
        elif self.grid[r][c] == 1:
            fill, outline = CELL_WALL, CELL_WALL_BORDER
        elif pos == self.start:
            fill, outline = CELL_START, ACCENT_GREEN
        elif pos == self.goal:
            fill, outline = CELL_GOAL, ACCENT_CYAN
        elif self.solver is not None and pos in self.solver.state:
            st = self.solver.state[pos]
            if st == "path":
                fill, outline = CELL_PATH, ACCENT_GREEN
            elif st == "expanded":
                fill, outline = CELL_EXPANDED, "#6366f1"
            else:
                fill, outline = CELL_OPEN, ACCENT_AMBER
        else:
            fill, outline = CELL_EMPTY, CELL_GRIDLINE

        self.canvas.itemconfig(rect, fill=fill, outline=outline)
        self._update_cell_label(pos, txt)

    def _update_cell_label(self, pos: Pos, txt_id: int) -> None:
        r, c = pos
        if self.grid[r][c] == 1 or pos in (self.start, self.goal):
            self.canvas.itemconfig(txt_id, text="")
        elif self.show_scores_var.get() and self.solver is not None and pos in self.solver.g_score:
            val = self.solver.g_score[pos] + self.solver.h_score.get(pos, 0)
            self.canvas.itemconfig(txt_id, text=str(val), fill=FG_PRIMARY)
        else:
            self.canvas.itemconfig(txt_id, text="")

    def _refresh_all_cell_labels(self) -> None:
        for r in range(self.rows):
            for c in range(self.cols):
                self._update_cell_label((r, c), self.cell_texts[r][c])
        self._enforce_z_order()

    def _redraw_full_grid(self) -> None:
        if self.trail_line_id is not None:
            self.canvas.delete(self.trail_line_id)
            self.trail_line_id = None
        for r in range(self.rows):
            for c in range(self.cols):
                self._paint_cell((r, c))
        self._draw_corner_badges()
        self._draw_robot(self.start, celebrating=False)

    # --- Mouse Editing & Hover Inspection ---

    def _event_to_cell(self, event: tk.Event) -> Optional[Pos]:  # type: ignore[type-arg]
        c = (event.x - 1) // self.cell_size
        r = (event.y - 1) // self.cell_size
        if 0 <= r < self.rows and 0 <= c < self.cols:
            return (r, c)
        return None

    def _apply_brush(self, pos: Pos, force_erase: bool = False) -> None:
        r, c = pos
        tool = "erase" if force_erase else self.tool_var.get()
        changed = False
        old_special: Optional[Pos] = None

        if tool == "wall":
            if pos not in (self.start, self.goal):
                val = 1 if self.drag_paint_value is None else self.drag_paint_value
                if self.grid[r][c] != val:
                    self.grid[r][c] = val
                    changed = True
        elif tool == "erase":
            if self.grid[r][c] != 0:
                self.grid[r][c] = 0
                changed = True
        elif tool == "start":
            if pos != self.goal and pos != self.start:
                old_special = self.start
                self.grid[r][c] = 0
                self.start = pos
                changed = True
        elif tool == "goal":
            if pos != self.start and pos != self.goal:
                old_special = self.goal
                self.grid[r][c] = 0
                self.goal = pos
                changed = True

        if changed:
            had_run = self.solver is not None or self.phase != "ready"
            self._clear_comparison()
            if had_run:
                self.reset_run()
            elif tool in ("wall", "erase"):
                # Fast single-cell repaint avoids full 504-cell churn on every drag pixel.
                self._paint_cell(pos)
            else:
                if old_special is not None:
                    self._paint_cell(old_special)
                self._paint_cell(pos)
                self._draw_corner_badges()
                self._draw_robot(self.start, celebrating=False)
            self._update_hover_bar()

    def _on_left_press(self, event: tk.Event) -> None:  # type: ignore[type-arg]
        if self.active_mouse_btn is not None:
            return
        self.canvas.focus_set()
        pos = self._event_to_cell(event)
        self.hover_cell = pos
        if pos is None:
            self.drag_paint_value = None
            return
        self.active_mouse_btn = 1
        if self.tool_var.get() == "wall" and pos not in (self.start, self.goal):
            self.drag_paint_value = 0 if self.grid[pos[0]][pos[1]] == 1 else 1
        else:
            self.drag_paint_value = None
        self._apply_brush(pos)

    def _on_left_drag(self, event: tk.Event) -> None:  # type: ignore[type-arg]
        if self.active_mouse_btn != 1:
            return
        pos = self._event_to_cell(event)
        self.hover_cell = pos
        if pos is not None:
            self._apply_brush(pos)
        self._update_hover_bar()

    def _on_left_release(self, _event: tk.Event) -> None:  # type: ignore[type-arg]
        if self.active_mouse_btn == 1:
            self.active_mouse_btn = None
            self.drag_paint_value = None

    def _on_right_press(self, event: tk.Event) -> None:  # type: ignore[type-arg]
        if self.active_mouse_btn is not None:
            return
        self.canvas.focus_set()
        pos = self._event_to_cell(event)
        self.hover_cell = pos
        if pos is None:
            return
        self.active_mouse_btn = 3
        self._apply_brush(pos, force_erase=True)

    def _on_right_drag(self, event: tk.Event) -> None:  # type: ignore[type-arg]
        if self.active_mouse_btn != 3:
            return
        pos = self._event_to_cell(event)
        self.hover_cell = pos
        if pos is not None:
            self._apply_brush(pos, force_erase=True)
        self._update_hover_bar()

    def _on_right_release(self, _event: tk.Event) -> None:  # type: ignore[type-arg]
        if self.active_mouse_btn == 3:
            self.active_mouse_btn = None

    def _on_focus_out(self, event: tk.Event) -> None:  # type: ignore[type-arg]
        if getattr(event, "widget", None) is not self.canvas:
            return
        self.active_mouse_btn = None
        self.drag_paint_value = None

    def _on_mouse_move(self, event: tk.Event) -> None:  # type: ignore[type-arg]
        pos = self._event_to_cell(event)
        if pos != self.hover_cell:
            self.hover_cell = pos
            self._update_hover_bar()

    def _on_mouse_leave(self, _event: tk.Event) -> None:  # type: ignore[type-arg]
        self.hover_cell = None
        self.hover_lbl.config(text=DEFAULT_HOVER_HINT)

    def _update_hover_bar(self) -> None:
        if self.hover_cell is None:
            self.hover_lbl.config(text=DEFAULT_HOVER_HINT)
            return
        r, c = self.hover_cell
        if self.grid[r][c] == 1:
            self.hover_lbl.config(text=f"Hover ({r:2d}, {c:2d}) | WALL (blocked obstacle)")
            return
        tag = " [START]" if self.hover_cell == self.start else (" [GOAL]" if self.hover_cell == self.goal else "")
        if self.solver is not None and self.hover_cell in self.solver.g_score:
            g = self.solver.g_score[self.hover_cell]
            h = self.solver.h_score.get(self.hover_cell, 0)
            st = self.solver.state.get(self.hover_cell, "unvisited")
            par = self.solver.parent.get(self.hover_cell)
            self.hover_lbl.config(
                text=f"Hover ({r:2d}, {c:2d}){tag} | state={st} | g={g}  h={h}  f={g + h} | parent={par}"
            )
        else:
            h_est = abs(r - self.goal[0]) + abs(c - self.goal[1])
            self.hover_lbl.config(
                text=f"Hover ({r:2d}, {c:2d}){tag} | unvisited | Manhattan h to goal = {h_est}"
            )

    # --- Playback State Machine ---

    def _on_algorithm_changed(self) -> None:
        new_algo = self.algo_var.get()
        if new_algo == self._last_algo:
            return
        self._last_algo = new_algo
        self.reset_run()
        algo_name = "A* (Manhattan)" if new_algo == "astar" else "Dijkstra (h = 0)"
        self.narration_lbl.config(text=f"Selected {algo_name}. Press Run (Space) or Step (Right Arrow).")

    def _on_speed_change(self, val: str) -> None:
        ms = int(float(val))
        self.speed_lbl.config(text="Instant" if ms == 0 else f"{ms} ms")

    def _on_walk_toggle(self) -> None:
        if not self.walk_robot_var.get() and self.phase in ("walking", "walk_paused"):
            self._cancel_timers()
            self._show_complete_path(self.walk_path)
            if self.walk_path:
                self.narration_lbl.config(
                    text=f"Robot arrived at Goal {self.goal}! Total shortest path cost = {len(self.walk_path) - 1} moves."
                )
            self._enter_finished_state(found=True)

    def reset_run(self) -> None:
        """Clear search progress and robot trail while preserving walls and comparison metrics."""
        self._cancel_timers()
        self.phase = "ready"
        self.solver = None
        self.step_gen = None
        self.active_cell = None
        self.walk_path = ()
        self.walk_index = 0
        self.run_btn.config(text="▶ Run", bg="#15803d", activebackground="#16a34a")
        self._set_status("READY", "#0c4a6e", ACCENT_CYAN)

        for key in self.metric_vars:
            self.metric_vars[key].set("—")
        self.stale_lbl.config(text="Stale PQ skipped (lazy deletion): 0")
        self.narration_lbl.config(text="Ready — press Run (Space) or Step (Right Arrow) to begin.")
        self._redraw_full_grid()
        self._update_hover_bar()

    def _ensure_solver_started(self) -> None:
        if self.solver is None:
            self.solver = GridStepSolver(self.grid, self.start, self.goal, algorithm=self.algo_var.get())
            self.step_gen = self.solver.steps()
            self.active_cell = None
            self._redraw_full_grid()

    def _enter_finished_state(self, found: bool) -> None:
        self._cancel_timers()
        self.phase = "finished"
        self.run_btn.config(text="▶ Run Again", bg="#15803d", activebackground="#16a34a")
        if found:
            self._set_status("PATH FOUND", "#14532d", ACCENT_GREEN)
        else:
            self._set_status("NO PATH", "#450a0a", ACCENT_RED)

    def toggle_run(self) -> None:
        if self.phase == "searching":
            self._cancel_timers()
            self.phase = "paused"
            self.run_btn.config(text="▶ Resume", bg="#15803d", activebackground="#16a34a")
            self._set_status("PAUSED", "#451a03", ACCENT_AMBER)
            return

        if self.phase == "walking":
            self._cancel_timers()
            self.phase = "walk_paused"
            self.run_btn.config(text="▶ Resume", bg="#15803d", activebackground="#16a34a")
            self._set_status("WALK PAUSED", "#451a03", ACCENT_AMBER)
            return

        if self.phase == "walk_paused":
            self.phase = "walking"
            self.run_btn.config(text="⏸ Pause", bg="#b45309", activebackground="#d97706")
            self._set_status("ROBOT WALKING", "#14532d", ACCENT_GREEN)
            self._animate_robot_walk()
            return

        if self.phase == "finished":
            self.reset_run()

        self._ensure_solver_started()
        self.phase = "searching"
        self.run_btn.config(text="⏸ Pause", bg="#b45309", activebackground="#d97706")
        self._set_status("SEARCHING", "#0c4a6e", ACCENT_CYAN)
        self._run_loop()

    def step_once(self) -> None:
        if self.phase == "searching":
            self._cancel_timers()
            self.phase = "paused"
            self.run_btn.config(text="▶ Resume", bg="#15803d", activebackground="#16a34a")

        if self.phase in ("walking", "walk_paused"):
            self._cancel_timers()
            self.phase = "walk_paused"
            self.run_btn.config(text="▶ Resume", bg="#15803d", activebackground="#16a34a")
            self._set_status("WALK STEP", "#14532d", ACCENT_GREEN)
            self._advance_robot_walk_step(schedule_next=False)
            return

        if self.phase == "finished":
            self.reset_run()

        self._ensure_solver_started()
        self.phase = "paused"
        self.run_btn.config(text="▶ Resume", bg="#15803d", activebackground="#16a34a")
        self._set_status("STEPPING", "#0c4a6e", ACCENT_CYAN)
        self._advance_one_step()

    def _run_loop(self) -> None:
        self.after_id = None
        if self.phase != "searching":
            return

        delay = self.speed_var.get()
        if delay == 0:
            self._drain_instant()
            return

        self._advance_one_step()
        if self.phase == "searching":
            self.after_id = self.root.after(delay, self._run_loop)

    def _drain_instant(self) -> None:
        """Complete search without intermediate per-node canvas redraw churn, then paint once."""
        if self.step_gen is None or self.solver is None:
            return
        self.active_cell = None
        last_evt: Optional[StepEvent] = None
        try:
            for evt in self.step_gen:
                last_evt = evt
                if evt.kind in ("found", "no_path"):
                    break
        except StopIteration:
            pass

        if last_evt is None:
            self._enter_finished_state(found=False)
            return

        # Single full-grid repaint + final metrics update.
        for r in range(self.rows):
            for c in range(self.cols):
                self._paint_cell((r, c))
        self._enforce_z_order()
        self._update_metrics_labels(last_evt)
        self._finish_search(last_evt)

    def _advance_one_step(self) -> None:
        if self.step_gen is None or self.solver is None:
            return

        if self.active_cell is not None:
            prev = self.active_cell
            self.active_cell = None
            self._paint_cell(prev)

        try:
            evt: StepEvent = next(self.step_gen)
        except StopIteration:
            self._enter_finished_state(found=False)
            return

        self._render_event(evt)

        if evt.kind in ("found", "no_path"):
            self._finish_search(evt)

    def _update_metrics_labels(self, evt: StepEvent) -> None:
        self.metric_vars["step"].set(str(evt.step_index))
        self.metric_vars["expanded"].set(str(evt.expanded_count))
        self.metric_vars["frontier"].set(str(evt.frontier_size))
        self.metric_vars["peak"].set(str(evt.peak_frontier))
        self.metric_vars["cost"].set(str(evt.g) if evt.kind == "found" else "—")
        self.stale_lbl.config(text=f"Stale PQ skipped (lazy deletion): {evt.stale_skipped}")
        self.narration_lbl.config(text=evt.message)
        self._update_hover_bar()

    def _render_event(self, evt: StepEvent) -> None:
        for nr, nc, _ng, _nh in evt.pushed:
            self._paint_cell((nr, nc))

        if evt.kind == "expand" and evt.cell is not None:
            self.active_cell = evt.cell
            if evt.cell not in (self.start, self.goal):
                self._paint_cell(evt.cell, override_fill=CELL_ACTIVE, override_outline="#e0f2fe")
            else:
                self._paint_cell(evt.cell)

        self._enforce_z_order()
        self._update_metrics_labels(evt)

    def _finish_search(self, evt: StepEvent) -> None:
        self._cancel_timers()
        algo_key = self.solver.algorithm if self.solver is not None else self.algo_var.get()
        summary = benchmark_solver(self.grid, self.start, self.goal, algo_key)
        self.metric_vars["cpu"].set(f"{summary.compute_ms:.2f} ms")
        self.comparison[algo_key] = summary
        self._update_comparison_display()

        if evt.kind == "found":
            self.walk_path = evt.path
            self.walk_index = 0
            if self.walk_robot_var.get() and len(self.walk_path) > 1:
                self.phase = "walking"
                self.run_btn.config(text="⏸ Pause", bg="#b45309", activebackground="#d97706")
                self._set_status("ROBOT WALKING", "#14532d", ACCENT_GREEN)
                self._animate_robot_walk()
            else:
                self._show_complete_path(evt.path)
                self._enter_finished_state(found=True)
        else:
            self._enter_finished_state(found=False)

    def _update_trail_line(self, cells: tuple[Pos, ...]) -> None:
        if len(cells) < 2:
            return
        coords: list[float] = []
        for cell in cells:
            coords.extend(self._cell_center(cell))
        trail_w = max(2, int(round(4 * (self.cell_size / 34.0))))
        if self.trail_line_id is None:
            self.trail_line_id = self.canvas.create_line(
                *coords, fill=ACCENT_GREEN, width=trail_w, capstyle="round", joinstyle="round", tags=("trail",)
            )
        else:
            self.canvas.coords(self.trail_line_id, *coords)
        self._enforce_z_order()

    def _show_complete_path(self, path: tuple[Pos, ...]) -> None:
        for cell in path:
            self._paint_cell(cell)
        self._update_trail_line(path)
        if path:
            self._draw_robot(path[-1], celebrating=True)

    def _animate_robot_walk(self) -> None:
        self.walk_after_id = None
        if self.phase != "walking":
            return
        self._advance_robot_walk_step(schedule_next=True)

    def _advance_robot_walk_step(self, schedule_next: bool) -> None:
        if not self.walk_path:
            self._enter_finished_state(found=True)
            return

        idx = min(self.walk_index, len(self.walk_path) - 1)
        cur_pos = self.walk_path[idx]
        self._paint_cell(cur_pos)
        if idx >= 1:
            self._update_trail_line(self.walk_path[: idx + 1])

        at_goal = idx == len(self.walk_path) - 1
        self._draw_robot(cur_pos, celebrating=at_goal)
        self.narration_lbl.config(
            text=(
                f"Robot arrived at Goal {self.goal}! Total shortest path cost = {len(self.walk_path) - 1} moves."
                if at_goal
                else f"Robot walking along optimal route: step {idx}/{len(self.walk_path) - 1} at {cur_pos}..."
            )
        )

        if at_goal:
            self._enter_finished_state(found=True)
            return

        self.walk_index = idx + 1
        if schedule_next and self.phase == "walking":
            walk_delay = max(30, min(95, self.speed_var.get() + 28))
            self.walk_after_id = self.root.after(walk_delay, self._animate_robot_walk)


def run_app() -> None:
    _enable_hidpi()
    root = tk.Tk()
    PathfindingVisualizerApp(root)
    root.mainloop()

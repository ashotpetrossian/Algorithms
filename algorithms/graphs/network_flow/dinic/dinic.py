"""Dinic's Maximum Flow (Level Graph + Iterative Blocking Flow) & Mice-and-Owls Matching."""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass
from typing import Sequence


@dataclass
class FlowEdge:
    to: int
    rev: int
    cap: int
    flow: int = 0

    @property
    def remaining(self) -> int:
        return self.cap - self.flow


class Dinic:
    """Computes maximum s-t flow in O(V^2 * E) general time and O(E * sqrt(V)) on unit networks."""

    def __init__(self, num_vertices: int) -> None:
        if num_vertices < 0:
            raise ValueError("num_vertices must be non-negative")
        self.n = num_vertices
        self.adj: list[list[FlowEdge]] = [[] for _ in range(num_vertices)]
        self._level: list[int] = [-1] * num_vertices
        self._ptr: list[int] = [0] * num_vertices

    def _check_vertex(self, v: int) -> None:
        if not (0 <= v < self.n):
            raise IndexError("vertex index out of range")

    def add_edge(self, u: int, v: int, capacity: int) -> None:
        self._check_vertex(u)
        self._check_vertex(v)
        if capacity < 0:
            raise ValueError("capacity must be non-negative")
        if u == v or capacity == 0:
            return
        fwd_idx = len(self.adj[u])
        rev_idx = len(self.adj[v])
        self.adj[u].append(FlowEdge(to=v, rev=rev_idx, cap=capacity, flow=0))
        self.adj[v].append(FlowEdge(to=u, rev=fwd_idx, cap=0, flow=0))

    def _reset_flows(self) -> None:
        for edges in self.adj:
            for e in edges:
                e.flow = 0

    def _bfs(self, source: int, sink: int) -> bool:
        self._level = [-1] * self.n
        self._level[source] = 0
        q: deque[int] = deque([source])
        while q:
            u = q.popleft()
            for e in self.adj[u]:
                if self._level[e.to] == -1 and e.remaining > 0:
                    self._level[e.to] = self._level[u] + 1
                    q.append(e.to)
        return self._level[sink] != -1

    def _augment_blocking(self, source: int, sink: int) -> int:
        node_stack: list[int] = [source]
        edge_stack: list[FlowEdge] = []

        while node_stack:
            u = node_stack[-1]
            if u == sink:
                bottleneck = min(e.remaining for e in edge_stack)
                for e in edge_stack:
                    e.flow += bottleneck
                    self.adj[e.to][e.rev].flow -= bottleneck
                return bottleneck

            edges = self.adj[u]
            advanced = False
            while self._ptr[u] < len(edges):
                e = edges[self._ptr[u]]
                if e.remaining > 0 and self._level[e.to] == self._level[u] + 1:
                    node_stack.append(e.to)
                    edge_stack.append(e)
                    advanced = True
                    break
                self._ptr[u] += 1

            if not advanced:
                node_stack.pop()
                if edge_stack:
                    edge_stack.pop()
                    # Current arc from parent led to dead end u; prune permanently for this phase.
                    self._ptr[node_stack[-1]] += 1

        return 0

    def max_flow(self, source: int, sink: int) -> int:
        self._check_vertex(source)
        self._check_vertex(sink)
        if source == sink:
            raise ValueError("source and sink must differ")
        self._reset_flows()

        total = 0
        while self._bfs(source, sink):
            self._ptr = [0] * self.n
            while True:
                pushed = self._augment_blocking(source, sink)
                if pushed == 0:
                    break
                total += pushed
        return total

    def min_cut_reachable(self, source: int) -> list[bool]:
        self._check_vertex(source)
        reach = [False] * self.n
        q: deque[int] = deque([source])
        reach[source] = True
        while q:
            u = q.popleft()
            for e in self.adj[u]:
                if not reach[e.to] and e.remaining > 0:
                    reach[e.to] = True
                    q.append(e.to)
        return reach


@dataclass(frozen=True)
class Point2D:
    x: int
    y: int


@dataclass(frozen=True)
class OwlHole:
    pos: Point2D
    capacity: int


def solve_mice_and_owls(
    mice: Sequence[Point2D],
    holes: Sequence[OwlHole],
    radius: int,
) -> int:
    """Maximum number of mice that can reach holes within Euclidean distance <= radius."""
    if radius < 0:
        raise ValueError("radius must be non-negative")
    for hole in holes:
        if hole.capacity < 0:
            raise ValueError("hole capacity must be non-negative")
    if not mice or not holes:
        return 0

    m = len(mice)
    h = len(holes)
    source = 0
    sink = m + h + 1
    r_sq = radius * radius

    dinic = Dinic(sink + 1)
    for i, mouse in enumerate(mice):
        dinic.add_edge(source, 1 + i, 1)
        for j, hole in enumerate(holes):
            if hole.capacity > 0:
                dx = mouse.x - hole.pos.x
                dy = mouse.y - hole.pos.y
                if dx * dx + dy * dy <= r_sq:
                    dinic.add_edge(1 + i, 1 + m + j, 1)
    for j, hole in enumerate(holes):
        if hole.capacity > 0:
            dinic.add_edge(1 + m + j, sink, hole.capacity)
    return dinic.max_flow(source, sink)

"""Capacity Scaling Maximum Flow (Iterative DFS) in O(E^2 * log U) time."""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass


@dataclass
class FlowEdge:
    to: int
    rev: int
    cap: int
    flow: int = 0

    @property
    def remaining(self) -> int:
        return self.cap - self.flow


class CapacityScaling:
    """Computes maximum s-t flow by pushing along edges with remaining >= delta."""

    def __init__(self, num_vertices: int) -> None:
        if num_vertices < 0:
            raise ValueError("num_vertices must be non-negative")
        self.n = num_vertices
        self.adj: list[list[FlowEdge]] = [[] for _ in range(num_vertices)]
        self._max_cap = 0
        self._visited: list[int] = [0] * num_vertices
        self._token = 0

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
        if capacity > self._max_cap:
            self._max_cap = capacity
        fwd_idx = len(self.adj[u])
        rev_idx = len(self.adj[v])
        self.adj[u].append(FlowEdge(to=v, rev=rev_idx, cap=capacity, flow=0))
        self.adj[v].append(FlowEdge(to=u, rev=fwd_idx, cap=0, flow=0))

    def _reset_flows(self) -> None:
        for edges in self.adj:
            for e in edges:
                e.flow = 0

    def _augment_dfs(self, source: int, sink: int, delta: int) -> int:
        self._token += 1
        self._visited[source] = self._token
        stack: list[list[int]] = [[source, 0]]
        path_edges: list[FlowEdge] = []

        while stack:
            frame = stack[-1]
            u = frame[0]
            if u == sink:
                bottleneck = min(e.remaining for e in path_edges)
                for e in path_edges:
                    e.flow += bottleneck
                    self.adj[e.to][e.rev].flow -= bottleneck
                return bottleneck

            edges = self.adj[u]
            idx = frame[1]
            if idx >= len(edges):
                stack.pop()
                if path_edges:
                    path_edges.pop()
                continue

            frame[1] = idx + 1
            e = edges[idx]
            if e.remaining >= delta and self._visited[e.to] != self._token:
                self._visited[e.to] = self._token
                path_edges.append(e)
                stack.append([e.to, 0])

        return 0

    def max_flow(self, source: int, sink: int) -> int:
        self._check_vertex(source)
        self._check_vertex(sink)
        if source == sink:
            raise ValueError("source and sink must differ")
        self._reset_flows()
        if self._max_cap == 0:
            return 0

        delta = 1 << (self._max_cap.bit_length() - 1)
        total = 0
        while delta > 0:
            while True:
                pushed = self._augment_dfs(source, sink, delta)
                if pushed == 0:
                    break
                total += pushed
            delta >>= 1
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

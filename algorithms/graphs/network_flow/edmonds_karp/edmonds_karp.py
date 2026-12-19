"""Edmonds-Karp Maximum Flow (BFS Shortest Augmenting Paths) in O(V * E^2) time."""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass
from typing import Optional


@dataclass
class FlowEdge:
    to: int
    rev: int
    cap: int
    flow: int = 0

    @property
    def remaining(self) -> int:
        return self.cap - self.flow


class EdmondsKarp:
    """Computes maximum s-t flow using BFS shortest augmenting paths in O(V * E^2)."""

    def __init__(self, num_vertices: int) -> None:
        if num_vertices < 0:
            raise ValueError("num_vertices must be non-negative")
        self.n = num_vertices
        self.adj: list[list[FlowEdge]] = [[] for _ in range(num_vertices)]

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

    def max_flow(self, source: int, sink: int) -> int:
        self._check_vertex(source)
        self._check_vertex(sink)
        if source == sink:
            raise ValueError("source and sink must differ")
        self._reset_flows()

        total_flow = 0
        while True:
            parent_node: list[Optional[int]] = [None] * self.n
            parent_edge: list[int] = [-1] * self.n
            parent_node[source] = source
            q: deque[int] = deque([source])

            while q and parent_node[sink] is None:
                u = q.popleft()
                for idx, e in enumerate(self.adj[u]):
                    if parent_node[e.to] is None and e.remaining > 0:
                        parent_node[e.to] = u
                        parent_edge[e.to] = idx
                        if e.to == sink:
                            break
                        q.append(e.to)

            if parent_node[sink] is None:
                break

            bottleneck: Optional[int] = None
            v = sink
            while v != source:
                u = parent_node[v]
                assert u is not None
                rem = self.adj[u][parent_edge[v]].remaining
                bottleneck = rem if bottleneck is None else min(bottleneck, rem)
                v = u
            assert bottleneck is not None

            v = sink
            while v != source:
                u = parent_node[v]
                assert u is not None
                e = self.adj[u][parent_edge[v]]
                e.flow += bottleneck
                self.adj[v][e.rev].flow -= bottleneck
                v = u

            total_flow += bottleneck

        return total_flow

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
